#pragma once

#include <entt/entt.hpp>

#include "ecs/Components.hpp"

/*
    Temblores de la Isla Celeste. La isla entera flota arriba y abajo y, cada cierto tiempo,
    avisa con una vibración suave y después tiembla. Mientras tiembla, la pelota no se queda
    quieta en el suelo. En los demás estadios no hace nada.
*/
namespace QuakeSystem
{
    void update(entt::registry& registry, float deltaTime);

    // Durante el temblor, las pelotas que tocan el suelo salen despedidas hacia arriba
    void shakeBalls(entt::registry& registry);

    bool isShaking(const Quake& quake);   // true solo en el temblor fuerte, no en el aviso
    float intensity(const Quake& quake);  // 0 = en calma, 1 = temblor al máximo
    Vector2 offset(const Quake& quake);   // Desplazamiento del dibujo: las físicas no cambian
}
