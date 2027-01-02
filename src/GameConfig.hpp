#pragma once

#include "physics/PhysicsGeometry.hpp"

/*
    Valores de ajuste del partido. Todas las velocidades van en px/s y las
    aceleraciones en px/s^2 (se multiplican por deltaTime).
*/
namespace GameConfig
{
    // Jugadores
    constexpr float PLAYER_SPEED = 300.0f;
    constexpr float JUMP_SPEED = -420.0f;
    constexpr float KICK_DURATION = 0.18f; // Tiempo que el pie está extendido
    constexpr float KICK_COOLDOWN = 0.35f; // Espera hasta poder volver a chutar
    constexpr float GIANT_HEAD_SCALE = 1.5f;

    // Suelo de hielo (Estadio Polar): la velocidad máxima es la misma, pero se tarda en llegar y en frenar
    constexpr float ICE_ACCELERATION = 900.0f; // Llega a PLAYER_SPEED en ~0.33 s
    constexpr float ICE_FRICTION = 380.0f;     // Patina ~120 px antes de pararse

    // Pelota
    constexpr float BALL_FRICTION = 120.0f;
    constexpr float CROSSBAR_PUSH = 120.0f; // Empujón si la pelota se queda parada en el larguero
    constexpr float SQUEEZE_SPEED = -420.0f; // Salto de la pelota cuando la aprietan entre los dos jugadores

    // Cerca del borde de arriba la pelota pesa más y hay un techo: así siempre se ve y vuelve antes al juego
    constexpr float HIGH_ZONE = 200.0f;     // Altura de la pantalla desde la que pesa más (píxeles)
    constexpr float HIGH_GRAVITY = 2.5f;    // Veces la gravedad del estadio

    // Restitución (e) de cada choque: 1 = rebote perfecto, 0 = no rebota
    constexpr float E_GROUND = 0.6f;
    constexpr float E_WALL = 0.7f;
    constexpr float E_CEILING = 0.3f; // Flojo: la pelota cae, no sale disparada hacia abajo
    constexpr float E_CROSSBAR = 0.8f;
    constexpr float E_PLAYER = 0.8f;
    constexpr float E_BALLS = 0.8f; // Entre las dos pelotas del Multibalón

    // Porterías
    constexpr float GOAL_WIDTH = 80.0f;
    constexpr float GOAL_HEIGHT = 150.0f;
    constexpr float CROSSBAR_THICKNESS = 12.0f;
    constexpr float GOAL_TOP = PhysicsGeometry::groundY - GOAL_HEIGHT;

    // Gravedad lunar (Estadio Lunar), respecto a la normal. Con la real, 0.17, los saltos se
    // saldrían de la pantalla y cada uno duraría más de 8 segundos.
    constexpr float MOON_GRAVITY = 0.45f;
    constexpr float MOON_JUMP = 0.8f; // Se salta un 40 % más alto y se tarda casi el doble en caer

    // Temblores (Isla Celeste)
    constexpr float QUAKE_FIRST_WAIT = 6.0f;  // Segundos hasta el primero
    constexpr int QUAKE_MIN_WAIT = 9;         // Espera al azar entre dos temblores
    constexpr int QUAKE_MAX_WAIT = 16;
    constexpr float QUAKE_WARNING = 0.8f;     // Vibración suave que avisa
    constexpr float QUAKE_DURATION = 1.8f;
    constexpr float QUAKE_AMPLITUDE = 7.0f;   // Píxeles
    constexpr float QUAKE_BALL_HOP = -220.0f; // Salto de la pelota (px/s). 0 = el temblor no la mueve
    constexpr float FLOAT_AMPLITUDE = 3.0f;   // Vaivén de la isla en calma (píxeles)

    // Partido
    constexpr int COUNTDOWN_SECONDS = 5; // Últimos segundos del partido que suenan
    constexpr float GOAL_BANNER_TIME = 1.5f;
}
