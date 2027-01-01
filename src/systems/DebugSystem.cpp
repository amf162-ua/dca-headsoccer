#include "DebugSystem.hpp"

#include "BallSystem.hpp"
#include "GameConfig.hpp"
#include "PlayerSystem.hpp"
#include "debug/DebugDraw.hpp"
#include "ecs/MatchEntities.hpp"
#include "physics/collision.hpp"

namespace
{
    constexpr float VELOCITY_SCALE = 0.08f;

    void renderPlayers(const entt::registry& registry)
    {
        for (auto [entity, player, kick, body] : registry.view<const Player, const Kick, const Body>().each())
        {
            DebugDraw::box(body.getRect(), LIME);
            DebugDraw::box(PlayerSystem::footRect(player, kick, body), ORANGE);
            DebugDraw::arrow(body.getPosition(), body.getVelocity(), VELOCITY_SCALE, SKYBLUE);
        }
    }

    void renderBalls(const entt::registry& registry, float speedFactor)
    {
        for (auto [entity, ball, body] : registry.view<const Ball, const Body>().each())
        {
            DebugDraw::box(body.getRect(), GOLD);
            DrawCircleLinesV(body.getPosition(), body.getRadius(), GRAY);
            DebugDraw::arrow(body.getPosition(), body.getVelocity(), VELOCITY_SCALE * speedFactor, SKYBLUE);
            DrawCircleV(body.getPosition(), 3.0f, MAGENTA);
        }
    }

    void renderPowerUp(const PowerUp& powerUp)
    {
        if (powerUp.isAvailable())
        {
            const Vector2 position = powerUp.getPosition();
            const float radius = powerUp.getRadius();
            DebugDraw::box({ position.x - radius, position.y - radius, radius * 2.0f, radius * 2.0f }, VIOLET);
            DrawCircleLinesV(position, radius, DARKPURPLE);
        }
    }

    void renderField(const entt::registry& registry)
    {
        for (auto [entity, goal, crossbar] : registry.view<const Goal, const Body>().each())
        {
            DebugDraw::box(goal.netArea, PURPLE);
            DebugDraw::box(crossbar.getRect(), ORANGE);
        }

        const float right = PhysicsGeometry::fieldWidth;
        const float ground = PhysicsGeometry::groundY;
        DrawLineEx({ 0.0f, ground }, { right, ground }, 2.0f, LIME);
        DrawLineEx({ 0.0f, 0.0f }, { 0.0f, GameConfig::GOAL_TOP }, 2.0f, ORANGE);
        DrawLineEx({ right, 0.0f }, { right, GameConfig::GOAL_TOP }, 2.0f, ORANGE);
    }

    // Simula la pelota hasta 240 fotogramas, suponiendo que los jugadores no se mueven
    void renderTrajectory(const entt::registry& registry, float deltaTime)
    {
        // Trabajamos con copias: la predicción no puede cambiar el partido
        Body ball = registry.get<Body>(MatchEntities::mainBall(registry));
        PowerUp powerUp = registry.ctx().get<PowerUp>();
        const auto players = MatchEntities::players(registry);
        Kick kicks[2] = { registry.get<Kick>(players[0]), registry.get<Kick>(players[1]) };

        Vector2 previous = ball.getPosition();
        DrawCircleV(previous, 3.0f, SKYBLUE);

        const int maximumSteps = 240;
        for (int step = 0; step < maximumSteps; ++step)
        {
            const float ballDeltaTime = powerUp.getBallDeltaTime(deltaTime);
            powerUp.update(deltaTime);
            const bool bounced = BallSystem::step(registry, ball, ballDeltaTime).bounced;

            const Vector2 current = ball.getPosition();
            DrawLineEx(previous, current, 2.0f, Fade(SKYBLUE, 0.8f));
            if (step % 8 == 0)
            {
                DrawCircleV(current, 2.5f, SKYBLUE);
            }
            if (bounced)
            {
                DrawCircleV(current, 4.0f, ORANGE);
            }

            if (BallSystem::scorerAt(registry, current) != 0)
            {
                DrawCircleV(current, 5.0f, GREEN);
                return;
            }

            for (const entt::entity player : players)
            {
                if (Collision::detectCircleAABB(ball, registry.get<Body>(player)).isColliding)
                {
                    DrawCircleV(current, 5.0f, RED);
                    return;
                }
            }

            for (int i = 0; i < 2; ++i)
            {
                PlayerSystem::updateKick(kicks[i], deltaTime);
                const auto [player, body] = registry.get<const Player, const Body>(players[i]);
                if (BallSystem::tryKick(player, kicks[i], body, powerUp, ball) != BallSystem::KickResult::None)
                {
                    DrawCircleV(current, 4.0f, ORANGE);
                }
            }
            previous = current;
        }
        DrawCircleV(previous, 4.0f, GRAY);
    }
}

void DebugSystem::handleInput()
{
    if (IsKeyPressed(KEY_F1))
    {
        enabled = !enabled;
        trajectory = false;
    }
    if (enabled && IsKeyPressed(KEY_F2))
    {
        trajectory = !trajectory;
    }
}

void DebugSystem::render(const entt::registry& registry, float deltaTime) const
{
    if (!enabled)
    {
        return;
    }

    const PowerUp& powerUp = registry.ctx().get<PowerUp>();
    if (trajectory)
    {
        renderTrajectory(registry, deltaTime > 0.0f ? deltaTime : 1.0f / 60.0f);
    }
    renderPlayers(registry);
    renderBalls(registry, powerUp.getBallSpeedFactor());
    renderPowerUp(powerUp);
    renderField(registry);

    DrawText("Modo depuracion: F1 para cerrar", 20, 100, 18, DARKGRAY);
    DrawText(trajectory ? "F2: ocultar trayectoria" : "F2: mostrar trayectoria", 20, 122, 18, DARKGRAY);
    if (trajectory)
    {
        DrawText("Prediccion aproximada; jugadores inmoviles", 20, 144, 14, GRAY);
    }
    DrawText(TextFormat("Velocidad pelota: %.0f%%", powerUp.getBallSpeedFactor() * 100.0f),
             20, 166, 16, DARKPURPLE);
}
