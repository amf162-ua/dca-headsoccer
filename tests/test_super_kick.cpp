#include <cassert>
#include <cmath>
#include <iostream>

#include "PowerUp.hpp"
#include "physics/PhysicsGeometry.hpp"

int main()
{
    PowerUp powerUp;
    assert(powerUp.isAvailable());

    // 1. Verificar que la esfera flota (cambia de posición en X e Y tras actualizar)
    const Vector2 startPos = powerUp.getPosition();
    powerUp.update(0.5f);
    const Vector2 movedPos = powerUp.getPosition();
    assert(std::fabs(movedPos.x - startPos.x) > 10.0f);
    assert(std::fabs(movedPos.y - startPos.y) > 5.0f);

    // Verificar que nunca se sale hacia las porterías tras varios segundos
    for (int i = 0; i < 100; ++i)
    {
        powerUp.update(0.1f);
        const Vector2 p = powerUp.getPosition();
        assert(p.x >= 180.0f && p.x <= PhysicsGeometry::fieldWidth - 180.0f);
    }

    // 2. Verificar que SuperKick se recoge, guarda al dueño (jugador 1) y expira
    powerUp.reset();
    powerUp.setType(PowerUpType::SuperKick);
    assert(powerUp.getType() == PowerUpType::SuperKick);

    Body collector;
    collector.setRectangleBody(PhysicsGeometry::playerWidth, PhysicsGeometry::playerHeight);
    collector.setPosition(powerUp.getPosition().x, powerUp.getPosition().y);

    assert(powerUp.tryCollect(collector, 1));
    assert(!powerUp.isAvailable());
    assert(powerUp.isActive(PowerUpType::SuperKick));
    assert(powerUp.getOwner() == 1);
    assert(powerUp.getRemainingTime() > 7.5f);

    // Al agotar su duración se desactiva y libera el dueño
    powerUp.update(10.0f);
    assert(!powerUp.isActive(PowerUpType::SuperKick));
    assert(powerUp.getOwner() == 0);

    std::cout << "test_super_kick OK\n";
    return 0;
}