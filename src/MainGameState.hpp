#pragma once
#include <GameState.hpp>
extern "C" {
    #include <raylib.h>
}
#include "physics/physics.hpp"
#include "physics/body.hpp"
#include "physics/collision.hpp"
#include "PowerUp.hpp"
#include "MultiBall.hpp"
#include "MatchRules.hpp"
#include "ResourcesManager.hpp"
#include "Stadium.hpp"
#include "Crowd.hpp"
#include <string>

struct Player {
    Body body;       // Posicion (CENTRO), velocidad (px/s) y caja del jugador
    Texture2D texture{}; // Sprite cargado y liberado por MainGameState.
    bool isGrounded; //comprobamos si el jugador está tocando el suelo
    float kickTimer;     // Tiempo que dura el pie extendido (ej: 0.18s)
    float kickCooldown;  // Tiempo antes de poder volver a chutar (ej: 0.35s)
    bool isFacingRight;  // true para J1 (mira a dcha), false para J2 (mira a izq)

    Rectangle getFootRect() const {
        Rectangle bodyRect = body.getRect();
        float footWidth = 24.0f;
        float footHeight = 14.0f;

        // El pie siempre está a ras del suelo (en la base del cuerpo)
        float footY = bodyRect.y + bodyRect.height - footHeight;

        // Si estamos chutando, el pie se estira 22 píxeles hacia adelante
        float extension = (kickTimer > 0.0f) ? 22.0f : 0.0f;

        // Posición base del pie: en la esquina delantera del jugador
        // J1 (isFacingRight): esquina delantera derecha + extensión
        // J2 (!isFacingRight): esquina delantera izquierda - extensión
        float footX = isFacingRight
            ? (bodyRect.x + bodyRect.width - 12.0f + extension)
            : (bodyRect.x - footWidth + 12.0f - extension);

        return { footX, footY, footWidth, footHeight };
    }

};

struct Goal {
    Rectangle netArea;   // Área de la red
    Body crossbar;       // Larguero superior (cuerpo STATIC para que la pelota rebote con las fisicas)
};

class MainGameState : public GameState
{
    private:
        Player player1;
        Player player2;
        Player npc;
        Body ball;           // Pelota: cuerpo circular DYNAMIC
        Physics physics;
        PowerUp powerUp;
        MultiBall multiBall; // Segunda pelota del power-up Multibalón

        Goal goalP1;
        Goal goalP2;

        MatchRules rules; // Marcador y tiempo del partido
        Texture2D ballTexture{};
        Texture2D goalNetTexture{};      // Red de la portería (dibujada para la portería izquierda)
        Texture2D goalCrossbarTexture{}; // Larguero
        StadiumId stadium;               // Estadio elegido en el menú
        Texture2D stadiumTexture{};      // Fondo del estadio (vacía si el estadio no tiene sprite)
        Texture2D grassTexture{};        // Césped (vacía si el estadio no tiene sprite)
        Crowd crowd;                     // Público animado de las gradas (si el estadio lo tiene)
        bool icyGround = false;          // true si el estadio tiene suelo de hielo (los jugadores patinan)

        float goalBannerTimer;       // Temporizador para el cartel de gol
        std::string goalBannerText;  // Texto a mostrar ("¡GOL DEL JUGADOR 1!", etc.)
        Color goalBannerColor;       // Color del cartel
        bool debugEnabled;
        bool trajectoryEnabled;
        float lastDeltaTime;

        // Menú de pausa (Esc): Continuar, Abandona Jugador 1, Abandona Jugador 2
        bool paused = false;
        int pauseSelection = 0;

        int lastTickSecond = 0; // Último segundo avisado en la cuenta atrás final

        void setPaused(bool value); // Para o reanuda también el sonido del público
        void playPickupSound();     // Sonido del power-up que se acaba de recoger
        void handlePauseInput();
        void choosePauseOption(int option);
        void renderPauseMenu();

        void resetPositions();
        void moveHorizontally(Vector2& velocity, int direction); // Aplica la tecla pulsada (con hielo, patinando)
        void keepPlayerInField(Player& player);                                // Suelo y limites de pantalla
        Collision::Contact collideBallWith(Body& circle, Body& other, float restitution);
        void updateKickTimers(Player& player, float deltaTime);
        void moveBall(Body& movingBall, float deltaTime);          // Movimiento y rebotes con el campo
        bool checkGoal(const Body& scoringBall);                   // Apunta el gol si la pelota ha entrado
        void hitBallWithPlayers(Body& targetBall);                 // Choques y patadas de los jugadores
        bool kickBall(Player& player, Body& targetBall);
        void renderDebug();
        void renderBallTrajectory();
        void renderHud(); // Marcador, reloj y aviso del power-up
        void renderGoalBanner();
        void renderBallSprite(Vector2 position, Color tint);
        void renderPowerUp();
        void renderPowerUpIcon(PowerUpType type, Vector2 position);
        void renderGoal(const Goal& goal, bool flipHorizontal);
        void renderField();
        void renderPlayer(const Player& player);

    public:
        explicit MainGameState(StadiumId stadium = StadiumId::Classic);

        void init() override;
        void handleInput() override;
        void update(float deltaTime) override;
        void render() override;

        void pause(){};
        void resume(){};

    
    private:
        char entered_key;
};
