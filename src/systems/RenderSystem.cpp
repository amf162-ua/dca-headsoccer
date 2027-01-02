#include "RenderSystem.hpp"

#include <cmath>

#include "AnimationSystem.hpp"
#include "PlayerSystem.hpp"
#include "GameConfig.hpp"
#include "PowerUp.hpp"
#include "ecs/Components.hpp"
#include "ecs/MatchEntities.hpp"
#include "physics/body.hpp"

namespace
{
    // Las texturas solo son visuales: las colisiones usan netArea y el cuerpo del larguero
    void renderGoals(const entt::registry& registry)
    {
        for (auto [entity, goal, crossbar, sprites] :
             registry.view<const Goal, const Body, const GoalSprites>().each())
        {
            // Un ancho de origen negativo hace que raylib dibuje la textura en espejo
            const float direction = goal.flipHorizontal ? -1.0f : 1.0f;
            const Rectangle netSource = { 0.0f, 0.0f, direction * sprites.net.width, (float)sprites.net.height };
            const Rectangle barSource = { 0.0f, 0.0f, direction * sprites.crossbar.width,
                                          (float)sprites.crossbar.height };
            DrawTexturePro(sprites.net, netSource, goal.netArea, { 0.0f, 0.0f }, 0.0f, WHITE);
            DrawTexturePro(sprites.crossbar, barSource, crossbar.getRect(), { 0.0f, 0.0f }, 0.0f, WHITE);
        }
    }

    void renderPowerUpIcon(PowerUpType type, Vector2 position)
    {
        switch (type)
        {
            case PowerUpType::SlowBall:
                // Dos barras de pausa: el objeto que frena la pelota.
                DrawRectangle((int)position.x - 7, (int)position.y - 8, 5, 16, WHITE);
                DrawRectangle((int)position.x + 2, (int)position.y - 8, 5, 16, WHITE);
                break;
            case PowerUpType::MultiBall:
                // Dos pelotas
                DrawCircle((int)position.x - 6, (int)position.y + 3, 6.0f, WHITE);
                DrawCircle((int)position.x + 6, (int)position.y - 3, 6.0f, BLACK);
                break;
            case PowerUpType::SuperKick:
                // Bota / destello potente
                DrawRectangle((int)position.x - 6, (int)position.y - 7, 6, 12, GOLD);
                DrawRectangle((int)position.x - 6, (int)position.y + 1, 13, 5, WHITE);
                break;
            case PowerUpType::FreezeOpponent:
                // Copo de nieve / cristal de hielo
                DrawLineEx({ position.x - 8.0f, position.y }, { position.x + 8.0f, position.y }, 2.5f, WHITE);
                DrawLineEx({ position.x, position.y - 8.0f }, { position.x, position.y + 8.0f }, 2.5f, WHITE);
                DrawLineEx({ position.x - 5.5f, position.y - 5.5f }, { position.x + 5.5f, position.y + 5.5f }, 2.0f, WHITE);
                DrawLineEx({ position.x - 5.5f, position.y + 5.5f }, { position.x + 5.5f, position.y - 5.5f }, 2.0f, WHITE);
                break;
            case PowerUpType::GiantHead:
                // Cabeza grande con dos pequeños puntos de ojos
                DrawCircle((int)position.x, (int)position.y, 9.0f, WHITE);
                DrawCircle((int)position.x - 3, (int)position.y - 1, 1.5f, BLACK);
                DrawCircle((int)position.x + 3, (int)position.y - 1, 1.5f, BLACK);
                break;
        }
    }

    void renderPowerUp(const PowerUp& powerUp)
    {
        if (!powerUp.isAvailable())
        {
            return;
        }
        const Vector2 position = powerUp.getPosition();
        const PowerUpInfo& info = PowerUp::getInfo(powerUp.getType());
        DrawCircleV(position, powerUp.getRadius() + 4.0f, Fade(info.color, 0.28f));
        DrawCircleV(position, powerUp.getRadius(), info.color);
        DrawCircleLinesV(position, powerUp.getRadius(), DARKPURPLE);
        renderPowerUpIcon(info.type, position);
    }

    // Bloque de hielo alrededor del jugador congelado
    void renderIceBlock(Rectangle bounds)
    {
        const Rectangle ice = { bounds.x - 4.0f, bounds.y - 4.0f, bounds.width + 8.0f, bounds.height + 8.0f };
        DrawRectangleRounded(ice, 0.2f, 6, Fade({ 110, 225, 255, 255 }, 0.45f));
        DrawRectangleRoundedLinesEx(ice, 0.2f, 6, 2.5f, { 210, 248, 255, 255 });
        // Destellos diagonales
        DrawLineEx({ ice.x + 8.0f, ice.y + 14.0f }, { ice.x + 22.0f, ice.y + 6.0f }, 2.0f, WHITE);
        DrawLineEx({ ice.x + ice.width - 24.0f, ice.y + ice.height - 10.0f },
                   { ice.x + ice.width - 8.0f, ice.y + ice.height - 20.0f }, 2.0f, WHITE);
    }

    void renderPlayers(const entt::registry& registry, const PowerUp& powerUp)
    {
        for (const entt::entity entity : MatchEntities::players(registry))
        {
            const auto [body, sprite, animation] = registry.get<const Body, const Sprite, const PlayerAnimation>(entity);
            DrawTexturePro(sprite.texture, AnimationSystem::source(animation.frame),
                           AnimationSystem::destination(body), { 0.0f, 0.0f }, 0.0f, WHITE);
        }

        if (powerUp.isActive(PowerUpType::FreezeOpponent))
        {
            const int frozen = (powerUp.getOwner() == 1) ? 1 : 0; // Índice del rival
            renderIceBlock(registry.get<Body>(MatchEntities::players(registry)[frozen]).getRect());
        }
    }

    // Estela de la patada y, con la Súper Patada, brillo dorado en la bota
    void renderKickEffects(const entt::registry& registry, const PowerUp& powerUp)
    {
        for (const entt::entity entity : MatchEntities::players(registry))
        {
            const auto [player, kick, body] = registry.get<const Player, const Kick, const Body>(entity);
            const bool superKick = powerUp.isActive(PowerUpType::SuperKick) && powerUp.getOwner() == player.number;
            const Rectangle foot = PlayerSystem::footRect(player, kick, body);
            const Vector2 center = { foot.x + foot.width / 2.0f, foot.y + foot.height / 2.0f };
            if (superKick)
            {
                const float pulse = 0.5f + 0.5f * std::sin((float)GetTime() * 9.0f);
                DrawCircleV(center, 15.0f + 3.0f * pulse, Fade(GOLD, 0.25f));
                DrawCircleV(center, 9.0f + 2.0f * pulse, Fade(GOLD, 0.35f));
            }

            const float elapsed = GameConfig::KICK_COOLDOWN - kick.cooldown;
            if (kick.cooldown > 0.0f && elapsed < GameConfig::KICK_DURATION)
            {
                // Arco por delante de la bota, que se desvanece
                const Rectangle bounds = body.getRect();
                const Vector2 hip = { bounds.x + bounds.width / 2.0f, bounds.y + bounds.height * 0.72f };
                const float fade = 1.0f - elapsed / GameConfig::KICK_DURATION;
                const float start = player.facingRight ? -5.0f : 130.0f;
                DrawRing(hip, 54.0f, superKick ? 66.0f : 60.0f, start, start + 55.0f, 16,
                         Fade(superKick ? GOLD : WHITE, 0.75f * fade));
            }
        }
    }

    // La pelota gira según avanza por el campo
    void renderBallSprite(const Body& ball, const Texture2D& texture, Color tint)
    {
        const Vector2 position = ball.getPosition();
        const float radius = ball.getRadius();
        DrawTexturePro(texture, { 0.0f, 0.0f, (float)texture.width, (float)texture.height },
                       { position.x, position.y, radius * 2.0f, radius * 2.0f },
                       { radius, radius }, position.x / radius * RAD2DEG, tint);
    }

    // Bola de plasma morada y rosa con halo y núcleo brillante
    void renderPlasmaBall(const Body& ball)
    {
        const Vector2 position = ball.getPosition();
        const float r = ball.getRadius();
        const float time = static_cast<float>(GetTime());
        const float pulse = 1.0f + 0.08f * std::sin(time * 10.0f);
        DrawCircleV(position, r * 1.25f * pulse, Fade({ 235, 65, 215, 255 }, 0.25f));
        DrawCircleV(position, r, { 135, 25, 195, 255 });
        DrawCircleV(position, r * 0.72f, { 245, 70, 210, 255 });

        // Nodos de plasma orbitando alrededor del núcleo
        const float spin = position.x * 0.05f + time * 4.0f;
        for (int i = 0; i < 3; ++i)
        {
            const float angle = spin + i * 2.094f;
            DrawCircleV({ position.x + std::cos(angle) * r * 0.55f, position.y + std::sin(angle) * r * 0.55f },
                        r * 0.20f, { 255, 185, 245, 240 });
        }

        DrawCircleV(position, r * 0.34f, { 255, 235, 255, 255 });
        DrawCircleLinesV(position, r, { 255, 110, 235, 255 });
    }

    void renderBalls(const entt::registry& registry, const PowerUp& powerUp, bool plasmaBall)
    {
        const entt::entity original = MatchEntities::mainBall(registry);
        const Texture2D& texture = registry.get<Sprite>(original).texture;

        // Los power-ups añaden un borde de color, pero no cambian el tipo de pelota del estadio
        const auto renderBall = [&](const Body& ball, Color tint)
        {
            plasmaBall ? renderPlasmaBall(ball) : renderBallSprite(ball, texture, tint);
        };

        const Body& body = registry.get<Body>(original);
        if (powerUp.isActive(PowerUpType::SlowBall))
        {
            DrawCircleV(body.getPosition(), body.getRadius() + 3.0f, Fade(VIOLET, 0.6f));
            renderBall(body, { 205, 165, 255, 255 }); // Pelota lenta: teñida de violeta
        }
        else
        {
            renderBall(body, WHITE);
        }

        const entt::entity extra = MatchEntities::extraBall(registry);
        if (registry.valid(extra))
        {
            // El borde naranja la distingue de la pelota original
            const Body& extraBody = registry.get<Body>(extra);
            DrawCircleV(extraBody.getPosition(), extraBody.getRadius() + 3.0f, ORANGE);
            renderBall(extraBody, WHITE);
        }
    }
}

namespace RenderSystem
{
    void render(const entt::registry& registry, bool plasmaBall)
    {
        const PowerUp& powerUp = registry.ctx().get<PowerUp>();
        renderGoals(registry);
        renderPowerUp(powerUp);
        renderKickEffects(registry, powerUp); // Detrás del jugador, para no tapar la bota
        renderPlayers(registry, powerUp);
        renderBalls(registry, powerUp, plasmaBall);
    }
}
