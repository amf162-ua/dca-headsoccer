#pragma once

#include <entt/entt.hpp>

// Modo depuración: F1 muestra cajas y velocidades, F2 la trayectoria prevista de la pelota.
class DebugSystem
{
    public:
        void handleInput();
        void render(const entt::registry& registry, float deltaTime) const;

    private:
        bool enabled = false;
        bool trajectory = false;
};
