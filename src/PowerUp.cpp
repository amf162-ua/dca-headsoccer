#include "PowerUp.hpp"
#include "physics/PhysicsGeometry.hpp"

namespace
{
    const float POWER_UP_RADIUS = 18.0f;
    const float POWER_UP_HEIGHT = 150.0f;
    const float RESPAWN_TIME = 12.0f;
    const float BALL_SPEED_FACTOR = 0.7f;

    // Todos los power-ups del juego. Al aparecer el objeto se elige uno al azar.
    const PowerUpInfo POWER_UPS[] = {
        { PowerUpType::SlowBall, "PELOTA LENTA", 12.0f, VIOLET },
        { PowerUpType::MultiBall, "MULTIBALÓN", 6.0f, ORANGE }
    };
    constexpr int POWER_UP_COUNT = sizeof(POWER_UPS) / sizeof(POWER_UPS[0]);
}

PowerUp::PowerUp()
{
    reset();
}

void PowerUp::reset()
{
    radius = POWER_UP_RADIUS;
    position = {PhysicsGeometry::fieldWidth / 2.0f, PhysicsGeometry::groundY - POWER_UP_HEIGHT};
    available = true;
    respawnTimer = 0.0f;
    effectTimer = 0.0f;
    owner = 0;
    chooseRandomType();
    activeType = type;
}

void PowerUp::chooseRandomType()
{
    type = POWER_UPS[GetRandomValue(0, POWER_UP_COUNT - 1)].type;
}

void PowerUp::update(float deltaTime)
{
    if (effectTimer > 0.0f)
    {
        effectTimer -= deltaTime;
        if (effectTimer < 0.0f)
        {
            effectTimer = 0.0f;
        }
        if (effectTimer == 0.0f)
        {
            owner = 0;
        }
    }

    if (!available)
    {
        respawnTimer -= deltaTime;
        if (respawnTimer <= 0.0f)
        {
            respawnTimer = 0.0f;
            available = true;
            chooseRandomType();
        }
    }
}

bool PowerUp::tryCollect(const Body& player, int playerNumber)
{
    if (!available || !CheckCollisionCircleRec(position, radius, player.getRect()))
    {
        return false;
    }

    available = false;
    respawnTimer = RESPAWN_TIME;
    activeType = type;
    effectTimer = getInfo(type).duration;
    owner = playerNumber;
    return true;
}

const PowerUpInfo& PowerUp::getInfo(PowerUpType wanted)
{
    for (const PowerUpInfo& info : POWER_UPS)
    {
        if (info.type == wanted)
        {
            return info;
        }
    }
    return POWER_UPS[0];
}

PowerUpType PowerUp::getType() const
{
    return type;
}

void PowerUp::setType(PowerUpType newType)
{
    type = newType;
}

bool PowerUp::isActive(PowerUpType wanted) const
{
    return effectTimer > 0.0f && activeType == wanted;
}

PowerUpType PowerUp::getActiveType() const
{
    return activeType;
}

int PowerUp::getOwner() const
{
    return owner;
}

bool PowerUp::isAvailable() const
{
    return available;
}

Vector2 PowerUp::getPosition() const
{
    return position;
}

float PowerUp::getRadius() const
{
    return radius;
}

float PowerUp::getRemainingTime() const
{
    return effectTimer;
}

float PowerUp::getBallSpeedFactor() const
{
    if (isActive(PowerUpType::SlowBall))
    {
        return BALL_SPEED_FACTOR;
    }
    return 1.0f;
}

float PowerUp::getBallDeltaTime(float deltaTime) const
{
    if (!isActive(PowerUpType::SlowBall))
    {
        return deltaTime;
    }

    float slowedTime = deltaTime;
    if (slowedTime > effectTimer)
    {
        slowedTime = effectTimer;
    }

    // Si el efecto termina en este fotograma, el resto del tiempo es normal.
    return slowedTime * BALL_SPEED_FACTOR + (deltaTime - slowedTime);
}
