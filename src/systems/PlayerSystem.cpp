#include "PlayerSystem.hpp"

#include <algorithm>
#include <cmath>

#include "GameConfig.hpp"
#include "PowerUp.hpp"
#include "ecs/MatchEntities.hpp"
#include "physics/physics.hpp"

namespace
{
    // En suelo normal la velocidad cambia de golpe. En HIELO se acerca poco a poco a la velocidad
    // objetivo: acelera con ICE_ACCELERATION y, si no se pulsa nada, frena despacio (patina).
    void moveHorizontally(Vector2& velocity, int direction, bool icy, float deltaTime)
    {
        const float targetSpeed = direction * GameConfig::PLAYER_SPEED;
        if (!icy)
        {
            velocity.x = targetSpeed;
            return;
        }

        const float rate = (direction != 0) ? GameConfig::ICE_ACCELERATION : GameConfig::ICE_FRICTION;
        const float maxChange = rate * deltaTime; // Lo máximo que puede cambiar en este fotograma
        if (velocity.x < targetSpeed)
        {
            velocity.x = std::min(velocity.x + maxChange, targetSpeed);
        }
        else
        {
            velocity.x = std::max(velocity.x - maxChange, targetSpeed);
        }
    }

    // Suelo y bordes de la pantalla
    void keepInField(Player& player, Body& body)
    {
        Vector2& position = body.getPosition();
        const float halfWidth = body.getWidth() / 2.0f;
        const float halfHeight = body.getHeight() / 2.0f;

        if (position.y + halfHeight >= PhysicsGeometry::groundY)
        {
            position.y = PhysicsGeometry::groundY - halfHeight;
            body.getVelocity().y = 0.0f;
            player.grounded = true;
        }

        if (position.x - halfWidth < 0.0f)
        {
            position.x = halfWidth;
        }
        if (position.x + halfWidth > PhysicsGeometry::fieldWidth)
        {
            position.x = PhysicsGeometry::fieldWidth - halfWidth;
        }
    }

    // Choque lateral: se reparte el solape y se frena a quien empuja hacia el otro
    void separateSideways(Body& left, Body& right, float overlap)
    {
        left.getPosition().x -= overlap / 2.0f;
        right.getPosition().x += overlap / 2.0f;
        left.getVelocity().x = std::min(left.getVelocity().x, 0.0f);
        right.getVelocity().x = std::max(right.getVelocity().x, 0.0f);
    }

    // Choque vertical: el de arriba se queda de pie sobre el otro
    void landOnTop(Player& player, Body& upper, float overlap)
    {
        upper.getPosition().y -= overlap;
        upper.getVelocity().y = 0.0f;
        player.grounded = true;
    }

    void collidePlayers(entt::registry& registry)
    {
        const auto [entity1, entity2] = MatchEntities::players(registry);
        auto [player1, body1] = registry.get<Player, Body>(entity1);
        auto [player2, body2] = registry.get<Player, Body>(entity2);

        const Rectangle rect1 = body1.getRect();
        const Rectangle rect2 = body2.getRect();
        if (!CheckCollisionRecs(rect1, rect2))
        {
            return;
        }

        const float overlapX = (rect1.x < rect2.x) ? (rect1.x + rect1.width - rect2.x)
                                                   : (rect2.x + rect2.width - rect1.x);
        const float overlapY = (rect1.y < rect2.y) ? (rect1.y + rect1.height - rect2.y)
                                                   : (rect2.y + rect2.height - rect1.y);

        if (overlapX < overlapY)
        {
            const bool firstIsLeft = body1.getPosition().x < body2.getPosition().x;
            separateSideways(firstIsLeft ? body1 : body2, firstIsLeft ? body2 : body1, overlapX);
        }
        else if (body1.getPosition().y < body2.getPosition().y)
        {
            landOnTop(player1, body1, overlapY);
        }
        else
        {
            landOnTop(player2, body2, overlapY);
        }

        // El empujón puede haber sacado a alguno de la pantalla
        keepInField(player1, body1);
        keepInField(player2, body2);
    }
}

namespace PlayerSystem
{
    void readKeyboard(entt::registry& registry)
    {
        for (auto [entity, controls, intent] : registry.view<const Controls, PlayerIntent>().each())
        {
            intent.direction = IsKeyDown(controls.left) ? -1 : (IsKeyDown(controls.right) ? 1 : 0);
            intent.jump = IsKeyPressed(controls.jump);
            intent.kick = IsKeyPressed(controls.kick);
        }
    }

    void applyIntents(entt::registry& registry, float deltaTime)
    {
        const PowerUp& powerUp = registry.ctx().get<PowerUp>();
        const bool icy = registry.ctx().get<Ground>().icy;
        const float jumpScale = registry.ctx().get<Gravity>().jump;
        const bool freezeActive = powerUp.isActive(PowerUpType::FreezeOpponent);

        for (auto [entity, player, body, kick, intent] :
             registry.view<Player, Body, Kick, const PlayerIntent>().each())
        {
            Vector2& velocity = body.getVelocity();
            if (freezeActive && powerUp.getOwner() != player.number)
            {
                velocity.x = 0.0f; // Congelado: ni se mueve, ni salta, ni chuta
                continue;
            }

            moveHorizontally(velocity, intent.direction, icy, deltaTime);

            if (intent.jump && player.grounded)
            {
                velocity.y = GameConfig::JUMP_SPEED * jumpScale;
                player.grounded = false;
            }
            if (intent.kick && kick.cooldown <= 0.0f)
            {
                kick.timer = GameConfig::KICK_DURATION;
                kick.cooldown = GameConfig::KICK_COOLDOWN;
            }
        }
    }

    void stop(entt::registry& registry)
    {
        for (auto [entity, player, body] : registry.view<const Player, Body>().each())
        {
            body.getVelocity().x = 0.0f;
        }
    }

    void move(entt::registry& registry, float deltaTime)
    {
        Physics physics;
        const float gravity = registry.ctx().get<Gravity>().scale;
        for (auto [entity, player, body, kick] : registry.view<Player, Body, Kick>().each())
        {
            physics.Gravity(body.getVelocity().y, deltaTime, gravity);
            updateKick(kick, deltaTime);
            physics.Integrate(body, deltaTime);
            keepInField(player, body);
        }
        collidePlayers(registry);
    }

    bool collectPowerUp(entt::registry& registry)
    {
        PowerUp& powerUp = registry.ctx().get<PowerUp>();
        for (const entt::entity entity : MatchEntities::players(registry))
        {
            if (powerUp.tryCollect(registry.get<Body>(entity), registry.get<Player>(entity).number))
            {
                return true;
            }
        }
        return false;
    }

    // El dueño crece manteniendo los pies en su sitio
    void applyGiantHead(entt::registry& registry)
    {
        const PowerUp& powerUp = registry.ctx().get<PowerUp>();
        const int giant = powerUp.isActive(PowerUpType::GiantHead) ? powerUp.getOwner() : 0;

        for (auto [entity, player, body] : registry.view<const Player, Body>().each())
        {
            const float scale = (player.number == giant) ? GameConfig::GIANT_HEAD_SCALE : 1.0f;
            const float height = PhysicsGeometry::playerHeight * scale;
            if (std::fabs(body.getHeight() - height) > 0.01f)
            {
                const float feetY = body.getPosition().y + body.getHeight() / 2.0f;
                body.setRectangleBody(PhysicsGeometry::playerWidth * scale, height);
                body.getPosition().y = feetY - height / 2.0f;
            }
        }
    }

    void updateKick(Kick& kick, float deltaTime)
    {
        kick.timer = std::max(kick.timer - deltaTime, 0.0f);
        kick.cooldown = std::max(kick.cooldown - deltaTime, 0.0f);
    }

    // El pie está en la base del cuerpo, en la esquina delantera, y se estira al chutar
    Rectangle footRect(const Player& player, const Kick& kick, const Body& body)
    {
        const float footWidth = 24.0f;
        const float footHeight = 14.0f;
        const float extension = (kick.timer > 0.0f) ? 22.0f : 0.0f;
        const Rectangle bounds = body.getRect();

        const float footX = player.facingRight
            ? (bounds.x + bounds.width - 12.0f + extension)
            : (bounds.x - footWidth + 12.0f - extension);
        return { footX, bounds.y + bounds.height - footHeight, footWidth, footHeight };
    }
}
