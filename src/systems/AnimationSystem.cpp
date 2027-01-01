#include "AnimationSystem.hpp"

#include <cmath>

#include "GameConfig.hpp"
#include "PowerUp.hpp"

namespace
{
    using namespace AnimationSystem;

    constexpr float IDLE_FRAME_TIME = 0.28f;
    constexpr float RUN_FRAME_DISTANCE = 20.0f; // Píxeles por fotograma: los pies no resbalan

    // Segundos desde el inicio de la patada en los que acaba cada fotograma
    constexpr float KICK_FRAME_ENDS[] = { 0.03f, 0.11f, 0.18f, 0.26f };

    // Fotograma de la patada, o -1 si ya ha terminado. Se usa la espera y no Kick::timer
    // porque timer se pone a cero al tocar la pelota y el gesto tiene que acabar.
    int kickFrame(const Kick& kick)
    {
        if (kick.cooldown <= 0.0f)
        {
            return -1;
        }
        const float elapsed = GameConfig::KICK_COOLDOWN - kick.cooldown;
        for (int i = 0; i < 4; ++i)
        {
            if (elapsed < KICK_FRAME_ENDS[i])
            {
                return KICK_START + i;
            }
        }
        return -1;
    }
}

namespace AnimationSystem
{
    void update(entt::registry& registry, float deltaTime)
    {
        const PowerUp& powerUp = registry.ctx().get<PowerUp>();
        const bool freezeActive = powerUp.isActive(PowerUpType::FreezeOpponent);

        for (auto [entity, player, body, kick, intent, animation] :
             registry.view<const Player, const Body, const Kick, const PlayerIntent, PlayerAnimation>().each())
        {
            if (freezeActive && powerUp.getOwner() != player.number)
            {
                continue; // Congelado en la postura que tenía
            }

            const Vector2 velocity = body.getVelocity();
            const bool running = player.grounded && intent.direction != 0 && std::fabs(velocity.x) > 1.0f;
            animation.idleTime += deltaTime;
            if (running)
            {
                // Hacia atrás, la carrera se ve al revés: los jugadores no se giran
                const float forward = player.facingRight ? velocity.x : -velocity.x;
                const float cycle = RUN_FRAME_DISTANCE * RUN_FRAMES;
                animation.runDistance = std::fmod(animation.runDistance + forward * deltaTime + cycle, cycle);
            }

            if (const int kicking = kickFrame(kick); kicking >= 0)
            {
                animation.frame = kicking;
            }
            else if (!player.grounded)
            {
                animation.frame = velocity.y < 0.0f ? JUMP_UP : JUMP_DOWN;
            }
            else if (running)
            {
                animation.frame = RUN_START + static_cast<int>(animation.runDistance / RUN_FRAME_DISTANCE) % RUN_FRAMES;
            }
            else
            {
                animation.frame = IDLE_START + static_cast<int>(animation.idleTime / IDLE_FRAME_TIME) % IDLE_FRAMES;
            }
        }
    }

    Rectangle source(int frame)
    {
        return { frame * FRAME_WIDTH, 0.0f, FRAME_WIDTH, FRAME_HEIGHT };
    }

    Rectangle destination(const Body& body)
    {
        // La Cabeza gigante agranda el cuerpo, así que el dibujo crece con él
        const Rectangle bounds = body.getRect();
        const float scale = bounds.height / PhysicsGeometry::playerHeight;
        const float width = FRAME_WIDTH * scale;
        const float height = FRAME_HEIGHT * scale;
        return { bounds.x + (bounds.width - width) / 2.0f, bounds.y + bounds.height - height, width, height };
    }
}
