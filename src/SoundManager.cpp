#include "SoundManager.hpp"
#include "ResourcesManager.hpp"

#include <algorithm>
#include <exception>

namespace
{
    // Mismo orden que SoundId
    const char* const SOUND_FILES[] = {
        "sounds/kick.wav",
        "sounds/super_kick.wav",
        "sounds/bounce.wav",
        "sounds/post.wav",
        "sounds/whistle.wav",
        "sounds/final_whistle.wav",
        "sounds/goal.wav",
        "sounds/power_up.wav",
        "sounds/freeze.wav",
        "sounds/tick.wav",
        "sounds/menu_move.wav",
        "sounds/menu_select.wav",
        "sounds/rumble.wav"
    };
    static_assert(sizeof(SOUND_FILES) / sizeof(SOUND_FILES[0]) == static_cast<std::size_t>(SoundId::Count),
                  "Cada SoundId necesita su fichero");

    const float CROWD_VOLUME = 0.22f;
    const float MIN_BOUNCE_SPEED = 90.0f;   // Por debajo la pelota solo rueda: no suena
    const float LOUD_BOUNCE_SPEED = 900.0f; // A partir de aquí suena al máximo
    const double BOUNCE_INTERVAL = 0.07;    // Segundos mínimos entre dos rebotes
}

SoundManager& SoundManager::instance()
{
    static SoundManager manager;
    return manager;
}

void SoundManager::init()
{
    if (ready)
    {
        return;
    }

    InitAudioDevice();
    if (!IsAudioDeviceReady())
    {
        TraceLog(LOG_WARNING, "No hay dispositivo de audio: el juego seguira sin sonido");
        return;
    }
    ready = true;

    for (std::size_t i = 0; i < sounds.size(); ++i)
    {
        try
        {
            sounds[i] = LoadSound(ResourcesManager::findAsset(SOUND_FILES[i], "el sonido").c_str());
        }
        catch (const std::exception& error)
        {
            TraceLog(LOG_WARNING, "%s", error.what());
        }
    }

    try
    {
        crowd = LoadMusicStream(ResourcesManager::findAsset("sounds/crowd_loop.wav", "el sonido").c_str());
        crowd.looping = true;
    }
    catch (const std::exception& error)
    {
        TraceLog(LOG_WARNING, "%s", error.what());
    }
}

void SoundManager::update()
{
    if (!ready)
    {
        return;
    }
    if (IsKeyPressed(KEY_N))
    {
        toggleMute();
    }
    if (IsMusicValid(crowd))
    {
        UpdateMusicStream(crowd);
    }
}

void SoundManager::shutdown()
{
    if (!ready)
    {
        return;
    }
    for (Sound& sound : sounds)
    {
        if (IsSoundValid(sound))
        {
            UnloadSound(sound);
        }
        sound = Sound{};
    }
    if (IsMusicValid(crowd))
    {
        UnloadMusicStream(crowd);
    }
    crowd = Music{};
    CloseAudioDevice();
    ready = false;
}

void SoundManager::play(SoundId id, float volume)
{
    if (!ready || id == SoundId::Count)
    {
        return;
    }
    const Sound& sound = sounds[static_cast<std::size_t>(id)];
    if (IsSoundValid(sound))
    {
        SetSoundVolume(sound, volume);
        PlaySound(sound);
    }
}

void SoundManager::playBounce(float impactSpeed)
{
    if (!ready || impactSpeed < MIN_BOUNCE_SPEED || GetTime() - lastBounceTime < BOUNCE_INTERVAL)
    {
        return;
    }
    lastBounceTime = GetTime();
    play(SoundId::Bounce, std::min(impactSpeed / LOUD_BOUNCE_SPEED, 1.0f));
}

void SoundManager::startCrowd()
{
    if (ready && IsMusicValid(crowd))
    {
        SetMusicVolume(crowd, CROWD_VOLUME);
        PlayMusicStream(crowd);
    }
}

void SoundManager::stopCrowd()
{
    if (ready && IsMusicValid(crowd))
    {
        StopMusicStream(crowd);
    }
}

void SoundManager::setCrowdPaused(bool value)
{
    if (!ready || !IsMusicValid(crowd))
    {
        return;
    }
    if (value)
    {
        PauseMusicStream(crowd);
    }
    else
    {
        ResumeMusicStream(crowd);
    }
}

void SoundManager::toggleMute()
{
    muted = !muted;
    if (ready)
    {
        SetMasterVolume(muted ? 0.0f : 1.0f);
    }
}

bool SoundManager::isMuted() const
{
    return muted;
}
