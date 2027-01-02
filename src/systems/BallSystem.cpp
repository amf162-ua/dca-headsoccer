#include "BallSystem.hpp"

#include <algorithm>
#include <cmath>

#include "GameConfig.hpp"
#include "PlayerSystem.hpp"
#include "SoundManager.hpp"
#include "ecs/MatchEntities.hpp"
#include "physics/collision.hpp"
#include "physics/physics.hpp"

namespace
{
    const float EXTRA_BALL_HEIGHT = 200.0f; // Cae desde arriba, en el centro del campo
    const float EXTRA_BALL_SPEED = 180.0f;  // Hacia la portería rival de quien recoge el objeto

    // Cuánto ha cambiado la velocidad en un choque: sirve para saber lo fuerte que ha sido
    float impactSpeed(Vector2 before, Vector2 after)
    {
        return std::hypot(after.x - before.x, after.y - before.y);
    }

    Collision::Contact collide(Body& ball, Body other, float restitution)
    {
        // "other" es una copia: jugadores y largueros tienen invMass = 0 y nunca se mueven al chocar
        const Collision::Contact contact = Collision::detectCircleAABB(ball, other);
        Collision::resolveContact(ball, other, contact, restitution);
        return contact;
    }

    bool bounceOnField(Body& ball)
    {
        Vector2& position = ball.getPosition();
        Vector2& velocity = ball.getVelocity();
        const float radius = ball.getRadius();
        bool bounced = false;

        if (position.y + radius >= PhysicsGeometry::groundY)
        {
            position.y = PhysicsGeometry::groundY - radius;
            velocity.y = -velocity.y * GameConfig::E_GROUND;
            bounced = true;
        }

        // Techo: el borde de arriba de la pantalla
        if (position.y - radius < 0.0f)
        {
            position.y = radius;
            velocity.y = std::fabs(velocity.y) * GameConfig::E_CEILING;
            bounced = true;
        }

        // Paredes laterales: solo por encima del larguero
        if (position.x - radius <= 0.0f && position.y < GameConfig::GOAL_TOP)
        {
            position.x = radius;
            velocity.x = -velocity.x * GameConfig::E_WALL;
            bounced = true;
        }
        if (position.x + radius >= PhysicsGeometry::fieldWidth && position.y < GameConfig::GOAL_TOP)
        {
            position.x = PhysicsGeometry::fieldWidth - radius;
            velocity.x = -velocity.x * GameConfig::E_WALL;
            bounced = true;
        }
        return bounced;
    }

    bool bounceOnCrossbars(const entt::registry& registry, Body& ball)
    {
        bool bounced = false;
        for (auto [entity, goal, crossbar] : registry.view<const Goal, const Body>().each())
        {
            const Collision::Contact contact = collide(ball, crossbar, GameConfig::E_CROSSBAR);
            if (!contact.isColliding)
            {
                continue;
            }
            bounced = true;

            // Si está encima (normal hacia arriba) y casi parada, la empujamos hacia el campo
            if (contact.normal.y < -0.5f && std::fabs(ball.getVelocity().x) < 30.0f)
            {
                ball.getVelocity().x = goal.crossbarPush;
            }
        }
        return bounced;
    }

    // Si los dos jugadores aprietan la pelota, separarla de uno la metería en el otro y acabaría
    // saliendo por su espalda. En vez de eso sale hacia arriba, por el hueco que queda entre ellos.
    bool escapeSqueeze(const entt::registry& registry, Body& ball)
    {
        const auto [entity1, entity2] = MatchEntities::players(registry);
        const Body& body1 = registry.get<Body>(entity1);
        const Body& body2 = registry.get<Body>(entity2);
        const bool firstIsLeft = body1.getPosition().x < body2.getPosition().x;
        const Body& left = firstIsLeft ? body1 : body2;
        const Body& right = firstIsLeft ? body2 : body1;

        const Vector2 position = ball.getPosition();
        const bool between = position.x > left.getPosition().x && position.x < right.getPosition().x;
        // Por encima de una cabeza ya no está atrapada: rebota como siempre
        const bool belowHeads = position.y > left.getRect().y && position.y > right.getRect().y;
        if (!between || !belowHeads)
        {
            return false;
        }

        // Está atrapada si, puesta en el centro del hueco, sigue tocando a los dos. No basta con mirar
        // dónde está: rebota tan rápido entre ellos que puede meterse en uno sin llegar a tocar al otro.
        Body centered = ball;
        centered.getPosition().x = (left.getRect().x + left.getWidth() + right.getRect().x) / 2.0f;
        if (!Collision::detectCircleAABB(centered, left).isColliding ||
            !Collision::detectCircleAABB(centered, right).isColliding)
        {
            return false;
        }

        ball.getPosition().x = centered.getPosition().x;
        ball.setVelocity(0.0f, GameConfig::SQUEEZE_SPEED * registry.ctx().get<Gravity>().jump);
        return true;
    }
}

namespace BallSystem
{
    void syncExtraBall(entt::registry& registry)
    {
        const PowerUp& powerUp = registry.ctx().get<PowerUp>();
        const bool wanted = powerUp.isActive(PowerUpType::MultiBall);
        const entt::entity current = MatchEntities::extraBall(registry);
        const bool exists = registry.valid(current);

        if (!wanted && exists)
        {
            registry.destroy(current);
        }
        else if (wanted && !exists)
        {
            Body& body = registry.get<Body>(MatchEntities::createBall(registry, true));
            body.setPosition(PhysicsGeometry::fieldWidth / 2.0f, EXTRA_BALL_HEIGHT);
            // El Jugador 1 ataca hacia la derecha
            body.setVelocity(powerUp.getOwner() == 1 ? EXTRA_BALL_SPEED : -EXTRA_BALL_SPEED, 0.0f);
        }
    }

    StepResult step(const entt::registry& registry, Body& ball, float deltaTime)
    {
        Physics physics;
        const float extraGravity = (ball.getPosition().y < GameConfig::HIGH_ZONE) ? GameConfig::HIGH_GRAVITY : 1.0f;
        physics.Gravity(ball.getVelocity().y, deltaTime, registry.ctx().get<Gravity>().scale * extraGravity);
        physics.ApplyFriction(ball.getVelocity().x, GameConfig::BALL_FRICTION, deltaTime);
        physics.Integrate(ball, deltaTime);

        StepResult result;
        const Vector2 beforeField = ball.getVelocity();
        const bool fieldBounce = bounceOnField(ball);
        result.fieldImpact = impactSpeed(beforeField, ball.getVelocity());

        const Vector2 beforeCrossbars = ball.getVelocity();
        const bool crossbarBounce = bounceOnCrossbars(registry, ball);
        result.crossbarImpact = impactSpeed(beforeCrossbars, ball.getVelocity());

        result.bounced = fieldBounce || crossbarBounce;
        return result;
    }

    void move(entt::registry& registry, float deltaTime)
    {
        for (auto [entity, ball, body] : registry.view<const Ball, Body>().each())
        {
            const StepResult result = step(registry, body, deltaTime);
            SoundManager::instance().playBounce(result.fieldImpact);
            if (result.crossbarImpact > 150.0f)
            {
                SoundManager::instance().play(SoundId::Post, std::min(result.crossbarImpact / 900.0f, 0.8f));
            }
        }

        // Las dos pelotas también chocan entre sí
        const entt::entity extra = MatchEntities::extraBall(registry);
        if (registry.valid(extra))
        {
            Body& original = registry.get<Body>(MatchEntities::mainBall(registry));
            Body& added = registry.get<Body>(extra);
            Collision::resolveContact(original, added, Collision::detectCircles(original, added),
                                      GameConfig::E_BALLS);
        }
    }

    int scorerAt(const entt::registry& registry, Vector2 position)
    {
        for (auto [entity, goal] : registry.view<const Goal>().each())
        {
            if (CheckCollisionPointRec(position, goal.netArea))
            {
                return goal.scorer;
            }
        }
        return 0;
    }

    int findScorer(const entt::registry& registry)
    {
        // Si entran las dos a la vez, cuenta la pelota original
        const int scorer = scorerAt(registry, registry.get<Body>(MatchEntities::mainBall(registry)).getPosition());
        const entt::entity extra = MatchEntities::extraBall(registry);
        if (scorer != 0 || !registry.valid(extra))
        {
            return scorer;
        }
        return scorerAt(registry, registry.get<Body>(extra).getPosition());
    }

    KickResult tryKick(const Player& player, Kick& kick, const Body& playerBody,
                       const PowerUp& powerUp, Body& ball)
    {
        const Rectangle foot = PlayerSystem::footRect(player, kick, playerBody);
        if (kick.timer <= 0.0f || !CheckCollisionCircleRec(ball.getPosition(), ball.getRadius(), foot))
        {
            return KickResult::None;
        }

        const bool superKick = powerUp.isActive(PowerUpType::SuperKick) &&
                               powerUp.getOwner() == player.number;
        const float horizontalSpeed = superKick ? 880.0f : 550.0f;
        const float verticalSpeed = superKick ? -460.0f : -380.0f;

        // La pelota lenta ya se ralentiza con getBallDeltaTime, aquí no hay que tocar nada
        ball.setVelocity(player.facingRight ? horizontalSpeed : -horizontalSpeed, verticalSpeed);
        kick.timer = 0.0f;
        return superKick ? KickResult::Super : KickResult::Normal;
    }

    void hitWithPlayers(entt::registry& registry)
    {
        const PowerUp& powerUp = registry.ctx().get<PowerUp>();
        const auto players = MatchEntities::players(registry);

        // Primero la original: si un pie alcanza las dos pelotas, solo chuta una
        for (const entt::entity entity : { MatchEntities::mainBall(registry), MatchEntities::extraBall(registry) })
        {
            if (!registry.valid(entity))
            {
                continue;
            }
            Body& ball = registry.get<Body>(entity);

            const Vector2 before = ball.getVelocity();
            if (!escapeSqueeze(registry, ball))
            {
                for (const entt::entity player : players)
                {
                    collide(ball, registry.get<Body>(player), GameConfig::E_PLAYER);
                }
            }
            SoundManager::instance().playBounce(impactSpeed(before, ball.getVelocity()));

            for (const entt::entity playerEntity : players)
            {
                auto [player, kick, body] = registry.get<Player, Kick, Body>(playerEntity);
                const KickResult result = tryKick(player, kick, body, powerUp, ball);
                if (result != KickResult::None)
                {
                    SoundManager::instance().play(result == KickResult::Super ? SoundId::SuperKick : SoundId::Kick);
                }
            }
        }
    }
}
