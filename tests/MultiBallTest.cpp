#include "PowerUp.hpp"
#include "ecs/MatchEntities.hpp"
#include "physics/collision.hpp"
#include "systems/BallSystem.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

// El jugador indicado recoge un power-up de ese tipo
void collect(entt::registry& registry, PowerUpType type, int playerNumber)
{
    PowerUp& powerUp = registry.ctx().get<PowerUp>();
    powerUp.reset();
    powerUp.setType(type);
    Body& player = registry.get<Body>(MatchEntities::players(registry)[playerNumber - 1]);
    player.setPosition(powerUp.getPosition().x, powerUp.getPosition().y);
    assert(powerUp.tryCollect(player, playerNumber));
}

bool hasExtraBall(const entt::registry& registry)
{
    return registry.valid(MatchEntities::extraBall(registry));
}

void testAppearsAndDisappears()
{
    entt::registry registry;
    MatchEntities::create(registry);
    BallSystem::syncExtraBall(registry);
    assert(!hasExtraBall(registry));

    // Aparece al recogerlo y sigue ahí mientras dura el efecto (6 s).
    collect(registry, PowerUpType::MultiBall, 1);
    BallSystem::syncExtraBall(registry);
    assert(hasExtraBall(registry));
    registry.ctx().get<PowerUp>().update(5.9f);
    BallSystem::syncExtraBall(registry);
    assert(hasExtraBall(registry));

    // Desaparece al acabarse, y la original sigue.
    registry.ctx().get<PowerUp>().update(0.2f);
    BallSystem::syncExtraBall(registry);
    assert(!hasExtraBall(registry));
    assert(registry.valid(MatchEntities::mainBall(registry)));
}

void testSpawnsOnceTowardsRival()
{
    entt::registry registry;
    MatchEntities::create(registry);
    collect(registry, PowerUpType::MultiBall, 1);
    BallSystem::syncExtraBall(registry);
    Body& extra = registry.get<Body>(MatchEntities::extraBall(registry));
    assert(extra.getVelocity().x > 0.0f); // El Jugador 1 ataca a la derecha

    // Actualizar no la devuelve al punto de salida ni crea otra.
    extra.setPosition(700.0f, 300.0f);
    BallSystem::syncExtraBall(registry);
    assert(registry.get<Body>(MatchEntities::extraBall(registry)).getPosition().x == 700.0f);
    assert(registry.view<Ball>().size() == 2);

    entt::registry other;
    MatchEntities::create(other);
    collect(other, PowerUpType::MultiBall, 2);
    BallSystem::syncExtraBall(other);
    assert(other.get<Body>(MatchEntities::extraBall(other)).getVelocity().x < 0.0f);
}

void testOtherPowerUpAndReset()
{
    entt::registry registry;
    MatchEntities::create(registry);
    collect(registry, PowerUpType::MultiBall, 1);
    BallSystem::syncExtraBall(registry);
    MatchEntities::resetPositions(registry);
    assert(!hasExtraBall(registry));

    // Otro power-up no crea pelotas.
    collect(registry, PowerUpType::SlowBall, 1);
    BallSystem::syncExtraBall(registry);
    assert(!hasExtraBall(registry));
}

void testBallsBounce()
{
    Body left, right;
    left.setCircleBody(20.0f);
    right.setCircleBody(20.0f);
    left.setPosition(0.0f, 0.0f);
    right.setPosition(50.0f, 0.0f);
    assert(!Collision::detectCircles(left, right).isColliding);

    // Se acercan y se solapan 10 px: se separan e intercambian el sentido.
    right.setPosition(30.0f, 0.0f);
    left.setVelocity(100.0f, 0.0f);
    right.setVelocity(-100.0f, 0.0f);
    Collision::resolveContact(left, right, Collision::detectCircles(left, right), 1.0f);
    assert(std::fabs(right.getPosition().x - left.getPosition().x - 40.0f) < 0.001f);
    assert(left.getVelocity().x < 0.0f && right.getVelocity().x > 0.0f);

    // Mismo centro: no debe dividir entre cero.
    right.setPosition(left.getPosition().x, left.getPosition().y);
    Collision::Contact contact = Collision::detectCircles(left, right);
    assert(contact.isColliding && !std::isnan(contact.normal.x));
}

int main()
{
    testAppearsAndDisappears();
    testSpawnsOnceTowardsRival();
    testOtherPowerUpAndReset();
    testBallsBounce();
    std::cout << "Pruebas del multibalon superadas." << std::endl;
    return 0;
}
