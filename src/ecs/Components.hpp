#pragma once

extern "C" {
    #include <raylib.h>
}

/*
    Componentes del ECS (EnTT). Solo guardan datos: la lógica está en src/systems.
    La clase Body (posición, velocidad y forma) se usa directamente como un componente más.

    Entidades del partido:
      - Jugador:  Player + Body + Controls + PlayerIntent + Kick + PlayerAnimation + Sprite
      - Pelota:   Ball + Body (y Sprite en la original)
      - Portería: Goal + Body (el larguero) + GoalSprites
    El power-up y el suelo, la gravedad y los temblores son únicos en el partido, así que van en registry.ctx().
*/
struct Player
{
    int number = 1;          // 1 o 2
    bool facingRight = true; // El Jugador 1 mira a la derecha y el 2 a la izquierda
    bool grounded = true;    // Solo se puede saltar desde el suelo
};

// Teclas de cada jugador
struct Controls
{
    int left = 0;
    int right = 0;
    int jump = 0;
    int kick = 0;
};

// Lo que el jugador quiere hacer en este fotograma
struct PlayerIntent
{
    int direction = 0; // -1 izquierda, 1 derecha, 0 quieto
    bool jump = false;
    bool kick = false;
};

struct Kick
{
    float timer = 0.0f;    // Tiempo que le queda al pie extendido
    float cooldown = 0.0f; // Tiempo que falta para poder volver a chutar
};

// Qué fotograma de la hoja de sprites se dibuja (ver AnimationSystem)
struct PlayerAnimation
{
    int frame = 0;
    float idleTime = 0.0f;    // Segundos, para la respiración
    float runDistance = 0.0f; // Píxeles recorridos dentro del ciclo de carrera
};

struct Ball
{
    bool extra = false; // true en la segunda pelota del power-up Multibalón
};

struct Goal
{
    Rectangle netArea{};
    int scorer = 0;             // Jugador que marca si la pelota entra aquí
    float crossbarPush = 0.0f;  // Empujón hacia el campo si la pelota se para en el larguero
    bool flipHorizontal = false; // La portería derecha es la izquierda en espejo
};

struct Sprite
{
    Texture2D texture{};
};

struct GoalSprites
{
    Texture2D net{};
    Texture2D crossbar{};
};

// Estado del suelo del estadio (en registry.ctx())
struct Ground
{
    bool icy = false; // Con hielo los jugadores patinan
};

// Gravedad del estadio, respecto a la normal (en registry.ctx())
struct Gravity
{
    float scale = 1.0f; // Jugadores y pelotas caen más despacio si es menor que 1
    float jump = 1.0f;  // Impulso del salto
};

// Temblores de la isla flotante (en registry.ctx())
struct Quake
{
    bool enabled = false;  // Solo en la Isla Celeste
    bool active = false;   // Avisando o temblando
    float wait = 0.0f;     // Segundos hasta el próximo temblor
    float elapsed = 0.0f;  // Segundos desde que empezó el aviso
    float clock = 0.0f;    // Tiempo total, para el vaivén de la isla
};
