#include "QuakeSystem.hpp"

#include <algorithm>
#include <cmath>

#include "GameConfig.hpp"
#include "SoundManager.hpp"
#include "physics/body.hpp"

namespace
{
    constexpr float WARNING_INTENSITY = 0.25f;
    constexpr float FADE_TIME = 0.6f; // El temblor se apaga poco a poco al final
    constexpr float TOTAL_TIME = GameConfig::QUAKE_WARNING + GameConfig::QUAKE_DURATION;

    float randomWait()
    {
        return GetRandomValue(GameConfig::QUAKE_MIN_WAIT, GameConfig::QUAKE_MAX_WAIT);
    }
}

namespace QuakeSystem
{
    void update(entt::registry& registry, float deltaTime)
    {
        Quake& quake = registry.ctx().get<Quake>();
        if (!quake.enabled)
        {
            return;
        }
        quake.clock += deltaTime;

        if (!quake.active)
        {
            quake.wait -= deltaTime;
            if (quake.wait <= 0.0f)
            {
                quake.active = true;
                quake.elapsed = 0.0f;
                SoundManager::instance().play(SoundId::Rumble);
            }
            return;
        }

        quake.elapsed += deltaTime;
        if (quake.elapsed >= TOTAL_TIME)
        {
            quake.active = false;
            quake.wait = randomWait();
        }
    }

    void shakeBalls(entt::registry& registry)
    {
        if (!isShaking(registry.ctx().get<Quake>()))
        {
            return;
        }
        for (auto [entity, ball, body] : registry.view<const Ball, Body>().each())
        {
            const bool onGround = body.getPosition().y + body.getRadius() >= PhysicsGeometry::groundY - 1.0f;
            if (onGround)
            {
                // Si ya botaba más fuerte, se respeta su bote
                body.getVelocity().y = std::min(body.getVelocity().y, GameConfig::QUAKE_BALL_HOP);
            }
        }
    }

    bool isShaking(const Quake& quake)
    {
        return quake.active && quake.elapsed >= GameConfig::QUAKE_WARNING;
    }

    float intensity(const Quake& quake)
    {
        if (!quake.active)
        {
            return 0.0f;
        }
        if (!isShaking(quake))
        {
            return WARNING_INTENSITY * quake.elapsed / GameConfig::QUAKE_WARNING;
        }
        return std::clamp((TOTAL_TIME - quake.elapsed) / FADE_TIME, 0.0f, 1.0f);
    }

    Vector2 offset(const Quake& quake)
    {
        if (!quake.enabled)
        {
            return { 0.0f, 0.0f };
        }
        const float shake = intensity(quake) * GameConfig::QUAKE_AMPLITUDE;
        const float floating = GameConfig::FLOAT_AMPLITUDE * std::sin(quake.clock * 1.3f);
        // Píxeles enteros: así no se deforma el pixel art
        return { std::round(shake * std::sin(quake.clock * 47.0f)),
                 std::round(floating + 0.7f * shake * std::sin(quake.clock * 61.0f)) };
    }
}
