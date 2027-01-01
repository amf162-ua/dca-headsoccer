#include "PowerUp.hpp"
#include "I18n.hpp"
#include "physics/PhysicsGeometry.hpp"
#include <cmath>

namespace
{
    const float POWER_UP_RADIUS = 18.0f;
    const float POWER_UP_BASE_HEIGHT = 155.0f;
    const float FLOAT_AMPLITUDE_Y = 32.0f;   // Oscilación vertical suave (px)
    const float FLOAT_FREQUENCY = 2.6f;      // Velocidad del vaivén vertical (rad/s)
    const float FLOAT_SPEED_X = 115.0f;      // Desplazamiento horizontal por el campo (px/s)
    const float FLOAT_MIN_X = 180.0f;        // Límite izquierdo (evita portería J1)
    const float FLOAT_MAX_X = PhysicsGeometry::fieldWidth - 180.0f; // Límite derecho (evita portería J2)

    const float RESPAWN_TIME = 12.0f;
    const float BALL_SPEED_FACTOR = 0.7f;

    // Todos los power-ups del juego. Al aparecer el objeto se elige uno al azar.
   const PowerUpInfo POWER_UPS[] = {
        { PowerUpType::SlowBall,       N_("PELOTA LENTA"),   12.0f, VIOLET },
        { PowerUpType::MultiBall,      N_("MULTIBALÓN"),      6.0f, ORANGE },
        { PowerUpType::SuperKick,      N_("SÚPER PATADA"),    8.0f, RED },
        { PowerUpType::FreezeOpponent, N_("CONGELAR RIVAL"),  3.5f, SKYBLUE },
        { PowerUpType::GiantHead,      N_("CABEZA GIGANTE"),  5.0f, LIME }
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
    available = true;
    respawnTimer = 0.0f;
    effectTimer = 0.0f;
    owner = 0;
    chooseRandomType();
    activeType = type;
    spawnFloating();
}

void PowerUp::spawnFloating()
{
    position = {
        PhysicsGeometry::fieldWidth / 2.0f,
        PhysicsGeometry::groundY - POWER_UP_BASE_HEIGHT
    };
    floatTimer = 0.0f;
    velocityX = (GetRandomValue(0, 1) == 0) ? -FLOAT_SPEED_X : FLOAT_SPEED_X;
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

    if (available)
    {
        // Movimiento flotante por el campo (vaivén horizontal + levitación vertical)
        floatTimer += deltaTime;
        position.x += velocityX * deltaTime;
        if (position.x <= FLOAT_MIN_X)
        {
            position.x = FLOAT_MIN_X;
            velocityX = std::fabs(velocityX);
        }
        else if (position.x >= FLOAT_MAX_X)
        {
            position.x = FLOAT_MAX_X;
            velocityX = -std::fabs(velocityX);
        }

        const float baseY = PhysicsGeometry::groundY - POWER_UP_BASE_HEIGHT;
        position.y = baseY + std::sin(floatTimer * FLOAT_FREQUENCY) * FLOAT_AMPLITUDE_Y;
    }
    else
    {
        respawnTimer -= deltaTime;
        if (respawnTimer <= 0.0f)
        {
            respawnTimer = 0.0f;
            available = true;
            chooseRandomType();
            spawnFloating();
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