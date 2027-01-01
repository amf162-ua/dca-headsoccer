#pragma once

#include <entt/entt.hpp>

// Dibuja las entidades del partido: porterías, power-up, jugadores y pelotas.
namespace RenderSystem
{
    // plasmaBall: la pelota del Estadio Lunar, dibujada como una bola de plasma
    void render(const entt::registry& registry, bool plasmaBall);
}
