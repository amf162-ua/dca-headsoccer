#pragma once

#include <array>

extern "C" {
    #include <raylib.h>
}

// Efectos de sonido del juego. Cada uno es un fichero de assets/sounds (ver SoundManager.cpp).
enum class SoundId
{
    Kick,
    SuperKick,
    Bounce,
    Post,
    Whistle,
    FinalWhistle,
    Goal,
    PowerUp,
    Freeze,
    Tick,
    MenuMove,
    MenuSelect,
    Rumble,
    Count
};

/**
    Sonidos del juego. Es un singleton, igual que ResourcesManager.
    Si el equipo no tiene tarjeta de sonido, falta algún fichero o no se ha llamado a init()
    (por ejemplo en los tests), todas las funciones no hacen nada y el juego sigue en silencio.
*/
class SoundManager
{
public:
    static SoundManager& instance();

    SoundManager(const SoundManager&) = delete;
    SoundManager& operator=(const SoundManager&) = delete;

    void init();     // Abre el audio y carga los sonidos. Llamar después de InitWindow().
    void update();   // Una vez por fotograma: mantiene el ambiente en marcha y lee la tecla N.
    void shutdown(); // Libera los sonidos y cierra el audio.

    void play(SoundId id, float volume = 1.0f);
    void playBounce(float impactSpeed); // Más fuerte cuanto mayor sea el golpe (px/s)

    void startCrowd();               // Murmullo del público durante el partido
    void stopCrowd();
    void setCrowdPaused(bool value); // Menú de pausa

    void toggleMute();
    bool isMuted() const;

private:
    SoundManager() = default;

    std::array<Sound, static_cast<std::size_t>(SoundId::Count)> sounds{};
    Music crowd{};
    bool ready = false;
    bool muted = false;
    double lastBounceTime = -1.0;
};
