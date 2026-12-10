#include "MultiBall.hpp"
#include "physics/PhysicsGeometry.hpp"

namespace
{
    const float SPAWN_HEIGHT = 200.0f; // Cae desde arriba, en el centro del campo
    const float SPAWN_SPEED = 180.0f;  // Hacia la portería rival de quien recoge el objeto
}

void MultiBall::update(const PowerUp& powerUp)
{
    const bool wanted = powerUp.isActive(PowerUpType::MultiBall);
    if (wanted && !active)
    {
        spawn(powerUp.getOwner());
    }
    active = wanted;
}

void MultiBall::spawn(int owner)
{
    ball.setCircleBody(PhysicsGeometry::ballRadius);
    ball.setBodyType(Body::bodyType::DYNAMIC);
    ball.setMass(1.0f);
    ball.setPosition(PhysicsGeometry::fieldWidth / 2.0f, SPAWN_HEIGHT);

    float speed = 0.0f;
    if (owner == 1) speed = SPAWN_SPEED;  // El Jugador 1 ataca hacia la derecha
    if (owner == 2) speed = -SPAWN_SPEED;
    ball.setVelocity(speed, 0.0f);
}

void MultiBall::reset()
{
    active = false;
}

bool MultiBall::isActive() const
{
    return active;
}

Body& MultiBall::getBall()
{
    return ball;
}
