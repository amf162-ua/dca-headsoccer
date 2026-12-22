#include "PowerUp.hpp"
#include "physics/PhysicsGeometry.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

bool approximatelyEqual(float actual, float expected)
{
    return std::fabs(actual - expected) < 0.0001f;
}

Body createTestPlayer(float x, float y)
{
    Body player;
    player.setRectangleBody(PhysicsGeometry::playerWidth, PhysicsGeometry::playerHeight);
    player.setBodyType(Body::bodyType::ANIMATED);
    player.setPosition(x, y);
    return player;
}

void testGiantHeadDurationAndOwner()
{
    PowerUp powerUp;
    powerUp.setType(PowerUpType::GiantHead);

    const PowerUpInfo& info = PowerUp::getInfo(PowerUpType::GiantHead);
    assert(approximatelyEqual(info.duration, 5.0f));

    Vector2 pos = powerUp.getPosition();
    Body player1 = createTestPlayer(pos.x, pos.y);

    assert(!powerUp.isActive(PowerUpType::GiantHead));
    assert(powerUp.getOwner() == 0);

    // El jugador 1 recoge Cabeza gigante
    assert(powerUp.tryCollect(player1, 1));
    assert(powerUp.isActive(PowerUpType::GiantHead));
    assert(powerUp.getOwner() == 1);
    assert(approximatelyEqual(powerUp.getRemainingTime(), 5.0f));

    // A los 3 s sigue activo
    powerUp.update(3.0f);
    assert(powerUp.isActive(PowerUpType::GiantHead));
    assert(powerUp.getOwner() == 1);
    assert(approximatelyEqual(powerUp.getRemainingTime(), 2.0f));

    // Al cumplir los 5 s se desactiva y pierde el dueño
    powerUp.update(2.0f);
    assert(!powerUp.isActive(PowerUpType::GiantHead));
    assert(powerUp.getOwner() == 0);
    assert(approximatelyEqual(powerUp.getRemainingTime(), 0.0f));
}

int main()
{
    testGiantHeadDurationAndOwner();
    std::cout << "Pruebas de Cabeza gigante superadas." << std::endl;
    return 0;
}