#pragma once

#include "physics/body.hpp"

/*
    Tipos de power-up. Para añadir uno nuevo:
1. Añadir aquí su valor.
2. Añadir su fila en la tabla POWER_UPS de PowerUp.cpp (nombre, duración y color).
3. Dibujar su icono en renderPowerUpIcon, en RenderSystem.cpp, (el compilador avisa si falta).
4. Aplicar su efecto donde toque preguntando powerUp.isActive(PowerUpType::...).
*/
enum class PowerUpType
{
    SlowBall,   // Ralentiza la pelota
    MultiBall,  // Aparece una segunda pelota
    SuperKick,   // El jugador que lo recoge chuta con mucha más potencia
    FreezeOpponent,
    GiantHead // Congela al jugador contrario durante unos segundos
};

struct PowerUpInfo
{
    PowerUpType type;
    const char* name;
    float duration; // Segundos que dura el efecto (como mucho, el tiempo de reaparición)
    Color color;    // Color del objeto en el campo
};

class PowerUp
{
    public:
        PowerUp();

        void reset();
        void update(float deltaTime);
        // playerNumber (1 o 2) es quien lo recoge: los efectos que dependen del jugador
        // lo consultan con getOwner().
        bool tryCollect(const Body& player, int playerNumber = 0);

        static const PowerUpInfo& getInfo(PowerUpType type);

        PowerUpType getType() const;              // El que se ofrece en el campo
        void setType(PowerUpType newType);        // Fija el tipo que se ofrece (útil en los tests)
        PowerUpType getActiveType() const;        // El del último efecto recogido
        bool isActive(PowerUpType wanted) const;  // ¿Está en marcha el efecto de ese tipo?
        int getOwner() const;                     // Jugador con el efecto activo (0 si no hay)

        bool isAvailable() const;
        Vector2 getPosition() const;
        float getRadius() const;
        float getRemainingTime() const;
        float getBallSpeedFactor() const;
        float getBallDeltaTime(float deltaTime) const;

    private:
        void chooseRandomType();
        void spawnFloating();

        Vector2 position;
        float velocityX;
        float floatTimer;
        float radius;
        bool available;
        float respawnTimer;
        float effectTimer;
        PowerUpType type;       // Tipo del objeto que se ofrece
        PowerUpType activeType; // Tipo del último efecto recogido
        int owner;
};