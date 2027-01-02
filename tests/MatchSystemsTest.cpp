#include "GameConfig.hpp"
#include "PowerUp.hpp"
#include "Stadium.hpp"
#include "ecs/MatchEntities.hpp"
#include "systems/BallSystem.hpp"
#include "systems/PlayerSystem.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>

// Pruebas de los sistemas del partido. No abren ventana: trabajan solo con el registro de entidades.
const float FRAME = 1.0f / 60.0f;

bool approximatelyEqual(float actual, float expected)
{
    return std::fabs(actual - expected) < 0.01f;
}

entt::entity player(const entt::registry& registry, int number)
{
    return MatchEntities::players(registry)[number - 1];
}

// Activa un power-up como si lo hubiera recogido ese jugador
void activate(entt::registry& registry, PowerUpType type, int number)
{
    PowerUp& powerUp = registry.ctx().get<PowerUp>();
    powerUp.setType(type);
    Body collector = registry.get<Body>(player(registry, number));
    collector.setPosition(powerUp.getPosition().x, powerUp.getPosition().y);
    assert(powerUp.tryCollect(collector, number));
}

void testKickoff()
{
    entt::registry registry;
    MatchEntities::create(registry);
    assert(registry.view<Player>().size() == 2);
    assert(registry.view<Goal>().size() == 2);
    assert(registry.view<Ball>().size() == 1);
    assert(registry.get<Player>(player(registry, 1)).facingRight);
    assert(!registry.get<Player>(player(registry, 2)).facingRight);
    assert(registry.get<Body>(MatchEntities::mainBall(registry)).getPosition().x == 540.0f);
}

void testRunAndJump()
{
    entt::registry registry;
    MatchEntities::create(registry);
    const entt::entity p1 = player(registry, 1);
    registry.get<PlayerIntent>(p1) = { 1, true, false };
    PlayerSystem::applyIntents(registry, FRAME);

    const Vector2 velocity = registry.get<Body>(p1).getVelocity();
    assert(velocity.x == GameConfig::PLAYER_SPEED);
    assert(velocity.y == GameConfig::JUMP_SPEED);
    assert(!registry.get<Player>(p1).grounded);

    // En el aire no puede volver a saltar
    registry.get<Body>(p1).getVelocity().y = 0.0f;
    PlayerSystem::applyIntents(registry, FRAME);
    assert(registry.get<Body>(p1).getVelocity().y == 0.0f);
}

void testIceSlides()
{
    entt::registry registry;
    MatchEntities::create(registry, true);
    const entt::entity p1 = player(registry, 1);
    registry.get<PlayerIntent>(p1).direction = 1;
    PlayerSystem::applyIntents(registry, FRAME);
    assert(approximatelyEqual(registry.get<Body>(p1).getVelocity().x, 15.0f));
}

// Salto completo: altura máxima y segundos en el aire
void measureJump(Gravity gravity, float& height, float& airTime)
{
    entt::registry registry;
    MatchEntities::create(registry, false, false, gravity);
    const entt::entity p1 = player(registry, 1);
    const float startY = registry.get<Body>(p1).getPosition().y;
    registry.get<PlayerIntent>(p1).jump = true;
    PlayerSystem::applyIntents(registry, FRAME);

    height = 0.0f;
    airTime = 0.0f;
    while (!registry.get<Player>(p1).grounded)
    {
        PlayerSystem::move(registry, FRAME);
        height = std::max(height, startY - registry.get<Body>(p1).getPosition().y);
        airTime += FRAME;
        assert(airTime < 10.0f);
    }
}

void testMoonGravity()
{
    const StadiumInfo& lunar = Stadiums::get(StadiumId::Lunar);
    const Gravity moon = { lunar.gravityScale, lunar.jumpScale };
    assert(moon.scale < 1.0f);

    float earthHeight = 0.0f, earthTime = 0.0f, moonHeight = 0.0f, moonTime = 0.0f;
    measureJump({}, earthHeight, earthTime);
    measureJump(moon, moonHeight, moonTime);
    assert(moonHeight > earthHeight * 1.3f && moonTime > earthTime * 1.6f);
    assert(PhysicsGeometry::groundY - PhysicsGeometry::playerHeight - moonHeight > 0.0f); // No se sale por arriba

    // La pelota también cae más despacio
    entt::registry earthMatch, moonMatch;
    MatchEntities::create(earthMatch);
    MatchEntities::create(moonMatch, false, false, moon);
    BallSystem::move(earthMatch, FRAME);
    BallSystem::move(moonMatch, FRAME);
    const float earthSpeed = earthMatch.get<Body>(MatchEntities::mainBall(earthMatch)).getVelocity().y;
    const float moonSpeed = moonMatch.get<Body>(MatchEntities::mainBall(moonMatch)).getVelocity().y;
    assert(approximatelyEqual(moonSpeed, earthSpeed * moon.scale));

    for (int i = 0; i < Stadiums::count(); ++i)
    {
        assert(Stadiums::at(i).id == StadiumId::Lunar || Stadiums::at(i).gravityScale == 1.0f);
    }
}

void testFreezeOnlyAffectsRival()
{
    entt::registry registry;
    MatchEntities::create(registry);
    activate(registry, PowerUpType::FreezeOpponent, 2);
    registry.get<PlayerIntent>(player(registry, 1)) = { 1, true, true };
    registry.get<PlayerIntent>(player(registry, 2)) = { -1, false, false };
    PlayerSystem::applyIntents(registry, FRAME);

    assert(registry.get<Body>(player(registry, 1)).getVelocity().x == 0.0f);
    assert(registry.get<Kick>(player(registry, 1)).timer == 0.0f);
    assert(registry.get<Body>(player(registry, 2)).getVelocity().x == -GameConfig::PLAYER_SPEED);
}

void testGiantHeadKeepsFeetOnGround()
{
    entt::registry registry;
    MatchEntities::create(registry);
    activate(registry, PowerUpType::GiantHead, 1);
    PlayerSystem::applyGiantHead(registry);

    const Rectangle giant = registry.get<Body>(player(registry, 1)).getRect();
    assert(approximatelyEqual(giant.height, PhysicsGeometry::playerHeight * GameConfig::GIANT_HEAD_SCALE));
    assert(approximatelyEqual(giant.y + giant.height, PhysicsGeometry::groundY));
    assert(registry.get<Body>(player(registry, 2)).getHeight() == PhysicsGeometry::playerHeight);
}

void testPlayersDoNotOverlap()
{
    entt::registry registry;
    MatchEntities::create(registry);
    Body& body1 = registry.get<Body>(player(registry, 1));
    Body& body2 = registry.get<Body>(player(registry, 2));
    body1.setPosition(500.0f, 560.0f);
    body2.setPosition(530.0f, 560.0f);
    PlayerSystem::move(registry, FRAME);
    assert(approximatelyEqual(body2.getPosition().x - body1.getPosition().x, PhysicsGeometry::playerWidth));
}

void testKicksTowardsRivalGoal()
{
    for (int number = 1; number <= 2; ++number)
    {
        entt::registry registry;
        MatchEntities::create(registry);
        const entt::entity kicker = player(registry, number);
        registry.get<Kick>(kicker).timer = GameConfig::KICK_DURATION;

        const Rectangle foot = PlayerSystem::footRect(registry.get<Player>(kicker), registry.get<Kick>(kicker),
                                                      registry.get<Body>(kicker));
        Body& ball = registry.get<Body>(MatchEntities::mainBall(registry));
        ball.setPosition(foot.x + foot.width / 2.0f, foot.y);
        BallSystem::hitWithPlayers(registry);
        assert(approximatelyEqual(ball.getVelocity().x, number == 1 ? 550.0f : -550.0f));
        assert(registry.get<Kick>(kicker).timer == 0.0f);
    }
}

// Issue #43: con la pelota entre los dos, no puede salir por la espalda de ninguno
void testBallDoesNotGoThroughPlayers()
{
    const StadiumInfo& lunar = Stadiums::get(StadiumId::Lunar);
    const Gravity gravities[] = { {}, { lunar.gravityScale, lunar.jumpScale } };
    // Empujan los dos, solo el Jugador 1 o solo el Jugador 2
    const int directions[][2] = { { 1, -1 }, { 1, 0 }, { 0, -1 } };

    for (const Gravity& gravity : gravities)
    for (const auto& direction : directions)
    for (const float height : { 0.0f, 30.0f, 60.0f })
    for (float ballX = 500.0f; ballX <= 580.0f; ballX += 4.0f)
    for (const bool kicking : { false, true })
    {
        entt::registry registry;
        MatchEntities::create(registry, false, false, gravity);
        const entt::entity p1 = player(registry, 1);
        const entt::entity p2 = player(registry, 2);
        Body& body1 = registry.get<Body>(p1);
        Body& body2 = registry.get<Body>(p2);
        Body& ball = registry.get<Body>(MatchEntities::mainBall(registry));
        body1.getPosition().x = 450.0f;
        body2.getPosition().x = 630.0f;
        ball.setPosition(ballX, PhysicsGeometry::groundY - ball.getRadius() - height);

        bool escaped = false;
        for (int frame = 0; frame < 90 && !escaped; ++frame)
        {
            registry.get<PlayerIntent>(p1) = { direction[0], false, kicking };
            registry.get<PlayerIntent>(p2) = { direction[1], false, kicking };
            PlayerSystem::applyIntents(registry, FRAME);
            PlayerSystem::move(registry, FRAME);
            BallSystem::move(registry, FRAME);
            BallSystem::hitWithPlayers(registry);

            // Por encima de las cabezas sí puede pasar al otro lado
            const Vector2 position = ball.getPosition();
            escaped = position.y < body1.getRect().y;
            assert(escaped || (position.x > body1.getPosition().x && position.x < body2.getPosition().x));
        }
        assert(escaped); // Y no se queda atrapada
    }
}

void testGoals()
{
    entt::registry registry;
    MatchEntities::create(registry);
    Body& ball = registry.get<Body>(MatchEntities::mainBall(registry));
    assert(BallSystem::findScorer(registry) == 0);
    ball.setPosition(40.0f, 550.0f);
    assert(BallSystem::findScorer(registry) == 2); // Portería izquierda: marca el Jugador 2
    ball.setPosition(1040.0f, 550.0f);
    assert(BallSystem::findScorer(registry) == 1);
}

// Por muy fuerte que salga hacia arriba, la pelota se sigue viendo y vuelve pronto
void testBallStaysOnScreen()
{
    const StadiumInfo& lunar = Stadiums::get(StadiumId::Lunar);
    const Gravity gravities[] = { {}, { lunar.gravityScale, lunar.jumpScale } };
    for (const Gravity& gravity : gravities)
    for (const float speed : { 500.0f, 1000.0f, 2500.0f })
    {
        entt::registry registry;
        MatchEntities::create(registry, false, false, gravity);
        Body& ball = registry.get<Body>(MatchEntities::mainBall(registry));
        ball.setVelocity(0.0f, -speed);

        float highTime = 0.0f;
        for (int frame = 0; frame < 300; ++frame)
        {
            BallSystem::move(registry, FRAME);
            assert(ball.getPosition().y >= ball.getRadius());
            highTime += (ball.getPosition().y < GameConfig::HIGH_ZONE) ? FRAME : 0.0f;
        }
        assert(highTime < 1.5f);
    }
}

void testBallDoesNotRestOnCrossbar()
{
    entt::registry registry;
    MatchEntities::create(registry);
    Body& ball = registry.get<Body>(MatchEntities::mainBall(registry));
    ball.setPosition(40.0f, GameConfig::GOAL_TOP - ball.getRadius());
    BallSystem::move(registry, FRAME);
    assert(ball.getVelocity().x == GameConfig::CROSSBAR_PUSH);
}

int main()
{
    testKickoff();
    testRunAndJump();
    testIceSlides();
    testMoonGravity();
    testFreezeOnlyAffectsRival();
    testGiantHeadKeepsFeetOnGround();
    testPlayersDoNotOverlap();
    testKicksTowardsRivalGoal();
    testBallDoesNotGoThroughPlayers();
    testGoals();
    testBallStaysOnScreen();
    testBallDoesNotRestOnCrossbar();
    std::cout << "Pruebas de los sistemas del partido superadas." << std::endl;
    return 0;
}
