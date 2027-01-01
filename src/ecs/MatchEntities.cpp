#include "MatchEntities.hpp"

#include "GameConfig.hpp"
#include "PowerUp.hpp"
#include "ResourcesManager.hpp"

namespace
{
    using PhysicsGeometry::playerWidth;
    using PhysicsGeometry::playerHeight;

    entt::entity createPlayer(entt::registry& registry, int number, const Controls& controls)
    {
        const entt::entity entity = registry.create();
        registry.emplace<Player>(entity, Player{ number, number == 1, true });
        registry.emplace<Controls>(entity, controls);
        registry.emplace<PlayerIntent>(entity);
        registry.emplace<Kick>(entity);
        registry.emplace<PlayerAnimation>(entity);

        // ANIMATED: se mueve con el teclado, pero la pelota no lo empuja (invMass = 0)
        Body& body = registry.emplace<Body>(entity);
        body.setRectangleBody(playerWidth, playerHeight);
        body.setBodyType(Body::bodyType::ANIMATED);
        return entity;
    }

    void createGoal(entt::registry& registry, bool rightSide)
    {
        using namespace GameConfig;
        const float left = rightSide ? PhysicsGeometry::fieldWidth - GOAL_WIDTH : 0.0f;

        const entt::entity entity = registry.create();
        Goal& goal = registry.emplace<Goal>(entity);
        goal.netArea = { left, GOAL_TOP, GOAL_WIDTH, GOAL_HEIGHT };
        goal.scorer = rightSide ? 1 : 2;
        goal.crossbarPush = rightSide ? -CROSSBAR_PUSH : CROSSBAR_PUSH;
        goal.flipHorizontal = rightSide;

        Body& crossbar = registry.emplace<Body>(entity);
        crossbar.setRectangleBody(GOAL_WIDTH, CROSSBAR_THICKNESS);
        crossbar.setBodyType(Body::bodyType::STATIC);
        crossbar.setPosition(left + GOAL_WIDTH / 2.0f, GOAL_TOP + CROSSBAR_THICKNESS / 2.0f);
    }

    entt::entity findBall(const entt::registry& registry, bool extra)
    {
        for (auto [entity, ball] : registry.view<const Ball>().each())
        {
            if (ball.extra == extra)
            {
                return entity;
            }
        }
        return entt::null;
    }
}

namespace MatchEntities
{
    void create(entt::registry& registry, bool icyGround, bool quakes, Gravity gravity)
    {
        registry.ctx().insert_or_assign(PowerUp{});
        registry.ctx().insert_or_assign(Ground{ icyGround });
        registry.ctx().insert_or_assign(gravity);
        registry.ctx().insert_or_assign(Quake{ quakes, false, GameConfig::QUAKE_FIRST_WAIT });

        createPlayer(registry, 1, { KEY_A, KEY_D, KEY_W, KEY_SPACE });
        createPlayer(registry, 2, { KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_L });
        createBall(registry, false);
        createGoal(registry, false);
        createGoal(registry, true);

        resetPositions(registry);
    }

    void loadSprites(entt::registry& registry)
    {
        ResourcesManager& resources = ResourcesManager::instance();
        for (auto [entity, player] : registry.view<const Player>().each())
        {
            registry.emplace_or_replace<Sprite>(entity, resources.getPlayerSheet(player.number));
        }
        for (const entt::entity entity : registry.view<const Goal>())
        {
            registry.emplace_or_replace<GoalSprites>(entity,
                resources.getTexture("sprites/goal_net.png"),
                resources.getTexture("sprites/goal_crossbar.png"));
        }
        registry.emplace_or_replace<Sprite>(mainBall(registry), resources.getTexture("sprites/ball.png"));
    }

    entt::entity createBall(entt::registry& registry, bool extra)
    {
        const entt::entity entity = registry.create();
        registry.emplace<Ball>(entity, extra);

        Body& body = registry.emplace<Body>(entity);
        body.setCircleBody(PhysicsGeometry::ballRadius);
        body.setBodyType(Body::bodyType::DYNAMIC);
        body.setMass(1.0f);

        return entity;
    }

    void resetPositions(entt::registry& registry)
    {
        for (auto [entity, player, body, kick, intent, animation] :
             registry.view<Player, Body, Kick, PlayerIntent, PlayerAnimation>().each())
        {
            // Las posiciones de Body son el CENTRO del cuerpo (esquina + mitad del tamaño)
            const float left = (player.number == 1) ? 100.0f : 830.0f;
            body.setRectangleBody(playerWidth, playerHeight);
            body.setPosition(left + playerWidth / 2.0f, PhysicsGeometry::groundY - playerHeight / 2.0f);
            body.setVelocity(0.0f, 0.0f);
            player.grounded = true;
            kick = {};
            intent = {};
            animation = {};
        }

        const entt::entity extra = extraBall(registry);
        if (registry.valid(extra))
        {
            registry.destroy(extra);
        }

        Body& ball = registry.get<Body>(mainBall(registry));
        ball.setPosition(PhysicsGeometry::fieldWidth / 2.0f, 400.0f);
        ball.setVelocity(0.0f, 0.0f);

        // Cada saque empieza con el objeto disponible y sin efectos
        registry.ctx().get<PowerUp>().reset();
    }

    std::array<entt::entity, 2> players(const entt::registry& registry)
    {
        std::array<entt::entity, 2> result{ entt::null, entt::null };
        for (auto [entity, player] : registry.view<const Player>().each())
        {
            result[player.number - 1] = entity;
        }
        return result;
    }

    entt::entity mainBall(const entt::registry& registry)
    {
        return findBall(registry, false);
    }

    entt::entity extraBall(const entt::registry& registry)
    {
        return findBall(registry, true);
    }
}
