#include "ResourcesManager.hpp"
#include "SoundManager.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>

int main()
{
    SoundManager& sounds = SoundManager::instance();

    // Sin init() (o sin tarjeta de sonido) nada debe fallar: el juego sigue en silencio
    sounds.play(SoundId::Kick);
    sounds.playBounce(500.0f);
    sounds.startCrowd();
    sounds.setCrowdPaused(true);
    sounds.stopCrowd();
    sounds.shutdown();

    assert(!sounds.isMuted());
    sounds.toggleMute();
    assert(sounds.isMuted());
    sounds.toggleMute();
    assert(!sounds.isMuted());

    // Todos los sonidos están en assets/ y raylib sabe leerlos
    const char* const files[] = {
        "kick", "super_kick", "bounce", "post", "whistle", "final_whistle", "goal",
        "power_up", "freeze", "tick", "menu_move", "menu_select", "rumble", "crowd_loop"
    };
    for (const char* name : files)
    {
        const std::string path = ResourcesManager::findAsset("sounds/" + std::string(name) + ".wav", "el sonido");
        Wave wave = LoadWave(path.c_str());
        assert(IsWaveValid(wave));
        assert(wave.frameCount > 0);
        UnloadWave(wave);
    }

    bool missingFileDetected = false;
    try
    {
        ResourcesManager::findAsset("sounds/no_existe.wav", "el sonido");
    }
    catch (const std::runtime_error&)
    {
        missingFileDetected = true;
    }
    assert(missingFileDetected);

    std::cout << "SoundManagerTest OK" << std::endl;
    return 0;
}
