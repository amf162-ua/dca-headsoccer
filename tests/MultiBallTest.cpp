#include "MultiBall.hpp"
#include "physics/PhysicsGeometry.hpp"
#include "physics/collision.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

// Power-up de Multibalón recogido por el jugador indicado
PowerUp collectedMultiBall(int playerNumber)
{
    PowerUp powerUp;
    powerUp.setType(PowerUpType::MultiBall);
    Body player;
    player.setRectangleBody(PhysicsGeometry::playerWidth, PhysicsGeometry::playerHeight);
    player.setPosition(powerUp.getPosition().x, powerUp.getPosition().y);
    assert(powerUp.tryCollect(player, playerNumber));
    return powerUp;
}

void testAppearsAndDisappears()
{
    MultiBall multiBall;
    multiBall.update(PowerUp());
    assert(!multiBall.isActive());

    // Aparece al recogerlo y sigue ahí mientras dura el efecto (6 s).
    PowerUp powerUp = collectedMultiBall(1);
    multiBall.update(powerUp);
    assert(multiBall.isActive());
    powerUp.update(5.9f);
    multiBall.update(powerUp);
    assert(multiBall.isActive());

    // Desaparece al acabarse.
    powerUp.update(0.2f);
    multiBall.update(powerUp);
    assert(!multiBall.isActive());
}

void testSpawnsOnceTowardsRival()
{
    MultiBall multiBall;
    PowerUp powerUp = collectedMultiBall(1);
    multiBall.update(powerUp);
    assert(multiBall.getBall().getVelocity().x > 0.0f); // El Jugador 1 ataca a la derecha

    // Actualizar no la devuelve al punto de salida.
    multiBall.getBall().setPosition(700.0f, 300.0f);
    multiBall.update(powerUp);
    assert(multiBall.getBall().getPosition().x == 700.0f);

    MultiBall other;
    other.update(collectedMultiBall(2));
    assert(other.getBall().getVelocity().x < 0.0f);
}

void testOtherPowerUpAndReset()
{
    MultiBall multiBall;
    multiBall.update(collectedMultiBall(1));
    multiBall.reset();
    assert(!multiBall.isActive());

    // Otro power-up no crea pelotas.
    PowerUp slow;
    slow.setType(PowerUpType::SlowBall);
    Body player;
    player.setRectangleBody(PhysicsGeometry::playerWidth, PhysicsGeometry::playerHeight);
    player.setPosition(slow.getPosition().x, slow.getPosition().y);
    assert(slow.tryCollect(player, 1));
    multiBall.update(slow);
    assert(!multiBall.isActive());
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
