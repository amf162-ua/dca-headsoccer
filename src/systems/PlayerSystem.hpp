#pragma once

#include <entt/entt.hpp>

#include "ecs/Components.hpp"
#include "physics/body.hpp"

// Movimiento de los jugadores: teclado, salto, patada, límites del campo y choque entre ellos.
namespace PlayerSystem
{
    void readKeyboard(entt::registry& registry);                 // Teclas -> PlayerIntent
    void applyIntents(entt::registry& registry, float deltaTime); // PlayerIntent -> velocidad y patada
    void stop(entt::registry& registry);                          // Los para en horizontal (cartel de gol)

    void move(entt::registry& registry, float deltaTime); // Gravedad, movimiento y choques
    bool collectPowerUp(entt::registry& registry);        // true si alguien acaba de recogerlo
    void applyGiantHead(entt::registry& registry);        // Ajusta el tamaño según el power-up

    void updateKick(Kick& kick, float deltaTime);
    Rectangle footRect(const Player& player, const Kick& kick, const Body& body);
}
