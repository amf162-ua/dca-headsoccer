#pragma once

#include <array>
#include <entt/entt.hpp>

#include "Components.hpp"
#include "physics/body.hpp"

// Creación y búsqueda de las entidades de un partido.
namespace MatchEntities
{
    // Crea jugadores, pelota y porterías, y deja todo listo para el saque.
    // No carga texturas: así los tests no necesitan abrir una ventana.
    void create(entt::registry& registry, bool icyGround = false, bool quakes = false,
                Gravity gravity = {});
    void loadSprites(entt::registry& registry);

    // Coloca a todos en posición de saque y quita los efectos activos
    void resetPositions(entt::registry& registry);

    entt::entity createBall(entt::registry& registry, bool extra);

    std::array<entt::entity, 2> players(const entt::registry& registry); // {Jugador 1, Jugador 2}
    entt::entity mainBall(const entt::registry& registry);
    entt::entity extraBall(const entt::registry& registry); // entt::null si no hay
}
