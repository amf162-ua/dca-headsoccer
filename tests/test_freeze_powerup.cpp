#include <cassert>
#include <iostream>

#include "PowerUp.hpp"
#include "physics/PhysicsGeometry.hpp"

int main()
{
    PowerUp powerUp;
    powerUp.setType(PowerUpType::FreezeOpponent);
    assert(powerUp.getType() == PowerUpType::FreezeOpponent);

    // El jugador 2 recoge el power-up -> debe congelar al jugador 1 (owner == 2)
    Body player2;
    player2.setRectangleBody(PhysicsGeometry::playerWidth, PhysicsGeometry::playerHeight);
    player2.setPosition(powerUp.getPosition().x, powerUp.getPosition().y);

    assert(powerUp.tryCollect(player2, 2));
    assert(!powerUp.isAvailable());
    assert(powerUp.isActive(PowerUpType::FreezeOpponent));
    assert(powerUp.getOwner() == 2);
    assert(powerUp.getRemainingTime() > 3.0f && powerUp.getRemainingTime() <= 3.5f);

    // Tras 4 segundos el efecto termina y el rival queda descongelado
    powerUp.update(4.0f);
    assert(!powerUp.isActive(PowerUpType::FreezeOpponent));
    assert(powerUp.getOwner() == 0);

    std::cout << "test_freeze_powerup OK\n";
    return 0;
}