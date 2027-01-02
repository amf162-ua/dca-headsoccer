#pragma once

#include <entt/entt.hpp>

// Dibuja las entidades del partido
namespace RenderSystem
{
    void render(const entt::registry& registry); // Porterías, power-up y jugadores

    // Aparte, para dibujarlas delante del marcador: si no, las taparía cuando van altas.
    // plasmaBall: la pelota del Estadio Lunar, dibujada como una bola de plasma
    void renderBalls(const entt::registry& registry, bool plasmaBall);
}
