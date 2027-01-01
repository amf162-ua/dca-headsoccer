#include "GameConfig.hpp"
#include "Stadium.hpp"
#include "ecs/MatchEntities.hpp"
#include "systems/BallSystem.hpp"
#include "systems/QuakeSystem.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

// Pruebas de los temblores de la Isla Celeste. No abren ventana.
const float FRAME = 1.0f / 60.0f;

void advance(entt::registry& registry, float seconds)
{
    for (float time = 0.0f; time < seconds; time += FRAME)
    {
        QuakeSystem::update(registry, FRAME);
    }
}

void testOnlyInSkyIsland()
{
    for (int i = 0; i < Stadiums::count(); ++i)
    {
        assert(Stadiums::at(i).quakes == (Stadiums::at(i).id == StadiumId::SkyIsland));
    }

    entt::registry registry;
    MatchEntities::create(registry);
    advance(registry, 60.0f);
    const Quake& quake = registry.ctx().get<Quake>();
    assert(!quake.active);
    assert(QuakeSystem::offset(quake).x == 0.0f && QuakeSystem::offset(quake).y == 0.0f);
}

void testWarningThenShakeThenCalm()
{
    entt::registry registry;
    MatchEntities::create(registry, false, true);
    const Quake& quake = registry.ctx().get<Quake>();

    advance(registry, GameConfig::QUAKE_FIRST_WAIT - 0.5f);
    assert(!quake.active);
    advance(registry, 0.5f + GameConfig::QUAKE_WARNING / 2.0f);
    assert(quake.active && !QuakeSystem::isShaking(quake));
    assert(QuakeSystem::intensity(quake) > 0.0f && QuakeSystem::intensity(quake) < 0.5f);
    advance(registry, GameConfig::QUAKE_WARNING);
    assert(QuakeSystem::isShaking(quake));
    assert(QuakeSystem::intensity(quake) == 1.0f);
    advance(registry, GameConfig::QUAKE_DURATION);
    assert(!quake.active);
    assert(QuakeSystem::intensity(quake) == 0.0f);
    assert(quake.wait > GameConfig::QUAKE_MIN_WAIT - 2.0f && quake.wait <= GameConfig::QUAKE_MAX_WAIT);
}

void testOffsetStaysSmall()
{
    entt::registry registry;
    MatchEntities::create(registry, false, true);
    const float limit = GameConfig::QUAKE_AMPLITUDE + GameConfig::FLOAT_AMPLITUDE;
    int quakes = 0;
    bool wasActive = false;
    for (int frame = 0; frame < 120 * 60; ++frame)
    {
        QuakeSystem::update(registry, FRAME);
        const Quake& quake = registry.ctx().get<Quake>();
        const Vector2 offset = QuakeSystem::offset(quake);
        assert(std::fabs(offset.x) <= limit && std::fabs(offset.y) <= limit);
        quakes += (quake.active && !wasActive) ? 1 : 0;
        wasActive = quake.active;
    }
    assert(quakes >= 6 && quakes <= 11); // Dos minutos de partido
}

void testBallHopsOnlyFromGroundAndWhileShaking()
{
    entt::registry registry;
    MatchEntities::create(registry, false, true);
    Quake& quake = registry.ctx().get<Quake>();
    Body& ball = registry.get<Body>(MatchEntities::mainBall(registry));
    ball.setPosition(540.0f, PhysicsGeometry::groundY - ball.getRadius());

    QuakeSystem::shakeBalls(registry);
    assert(ball.getVelocity().y == 0.0f); // En calma

    quake.active = true;
    quake.elapsed = GameConfig::QUAKE_WARNING + 0.1f;
    QuakeSystem::shakeBalls(registry);
    assert(ball.getVelocity().y == GameConfig::QUAKE_BALL_HOP);
    assert(ball.getVelocity().x == 0.0f);

    ball.setPosition(540.0f, 400.0f);
    ball.setVelocity(0.0f, 50.0f);
    QuakeSystem::shakeBalls(registry);
    assert(ball.getVelocity().y == 50.0f); // En el aire no le afecta
}

int main()
{
    testOnlyInSkyIsland();
    testWarningThenShakeThenCalm();
    testOffsetStaysSmall();
    testBallHopsOnlyFromGroundAndWhileShaking();
    std::cout << "Pruebas de los temblores superadas." << std::endl;
    return 0;
}
