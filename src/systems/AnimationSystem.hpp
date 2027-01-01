#pragma once

#include <entt/entt.hpp>

#include "ecs/Components.hpp"
#include "physics/body.hpp"

/*
    Animación de los jugadores. Elige el fotograma de la hoja de sprites según lo que hace
    cada uno: reposo, carrera, salto o patada. No cambia las físicas ni las colisiones.
*/
namespace AnimationSystem
{
    // Hoja de sprites: una fila de fotogramas. El cuerpo (50x80) no llena el fotograma,
    // porque la pierna y los brazos salen de él.
    constexpr int FRAME_COUNT = 18;
    constexpr float FRAME_WIDTH = 122.0f;
    constexpr float FRAME_HEIGHT = 96.0f;

    constexpr int IDLE_START = 0;
    constexpr int IDLE_FRAMES = 4;
    constexpr int RUN_START = 4;
    constexpr int RUN_FRAMES = 8;
    constexpr int JUMP_UP = 12;
    constexpr int JUMP_DOWN = 13;
    constexpr int KICK_START = 14; // Impulso, golpe, final y recogida

    void update(entt::registry& registry, float deltaTime);

    Rectangle source(int frame);          // Zona de la hoja
    Rectangle destination(const Body& body); // Dónde se dibuja, con los pies en el suelo
}
