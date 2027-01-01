#pragma once

#include <entt/entt.hpp>

#include "PowerUp.hpp"
#include "ecs/Components.hpp"
#include "physics/body.hpp"

// Pelotas: movimiento, rebotes, goles y patadas. Sirve igual para una pelota que para dos.
namespace BallSystem
{
    // Lo fuertes que han sido los rebotes de un paso de simulación (0 = no ha rebotado)
    struct StepResult
    {
        float fieldImpact = 0.0f;
        float crossbarImpact = 0.0f;
        bool bounced = false;
    };

    enum class KickResult { None, Normal, Super };

    void syncExtraBall(entt::registry& registry); // Crea o quita la pelota del Multibalón
    void move(entt::registry& registry, float deltaTime);
    int findScorer(const entt::registry& registry); // Jugador que acaba de marcar (0 si no hay gol)
    void hitWithPlayers(entt::registry& registry);

    // Cálculos sin sonido ni cambios en otras entidades: también los usa la predicción de trayectoria
    StepResult step(const entt::registry& registry, Body& ball, float deltaTime);
    int scorerAt(const entt::registry& registry, Vector2 position);
    KickResult tryKick(const Player& player, Kick& kick, const Body& playerBody,
                       const PowerUp& powerUp, Body& ball);
}
