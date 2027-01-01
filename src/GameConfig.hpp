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

    // Restitución (e) de cada choque: 1 = rebote perfecto, 0 = no rebota
    constexpr float E_GROUND = 0.6f;
    constexpr float E_WALL = 0.7f;
    constexpr float E_CROSSBAR = 0.8f;
    constexpr float E_PLAYER = 0.8f;
    constexpr float E_BALLS = 0.8f; // Entre las dos pelotas del Multibalón

    // Porterías
    constexpr float GOAL_WIDTH = 80.0f;
    constexpr float GOAL_HEIGHT = 150.0f;
    constexpr float CROSSBAR_THICKNESS = 12.0f;
    constexpr float GOAL_TOP = PhysicsGeometry::groundY - GOAL_HEIGHT;

    // Partido
    constexpr int COUNTDOWN_SECONDS = 5; // Últimos segundos del partido que suenan
    constexpr float GOAL_BANNER_TIME = 1.5f;
}
