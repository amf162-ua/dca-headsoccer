#include <MainGameState.hpp>
#include <GameOverState.hpp>
#include <StateMachine.hpp>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <raylib.h>

#include "Screen.hpp"
#include "SoundManager.hpp"
#include "Theme.hpp"
#include "debug/DebugDraw.hpp"
#include "physics/PhysicsGeometry.hpp"

/*
    Todas las velocidades van en px/s y las aceleraciones en px/s^2 (se multiplican por deltaTime).
    Los valores son los de antes (que iban por frame) multiplicados por 60, para que el juego se sienta igual.
*/
namespace
{
    const float GROUND_Y = PhysicsGeometry::groundY;
    const float FIELD_WIDTH = PhysicsGeometry::fieldWidth;

    const float PLAYER_WIDTH = PhysicsGeometry::playerWidth;
    const float PLAYER_HEIGHT = PhysicsGeometry::playerHeight;
    const float PLAYER_SPEED = 300.0f;  // Antes 5 px/frame
    const float JUMP_SPEED = -420.0f;   // Antes -7 px/frame

    // Suelo de hielo (Estadio Polar): la velocidad maxima es la misma, pero se tarda en llegar y en frenar
    const float ICE_ACCELERATION = 900.0f; // px/s^2 al pulsar: llega a PLAYER_SPEED en ~0.33s
    const float ICE_FRICTION = 380.0f;     // px/s^2 al soltar: patina ~120 px antes de pararse

    const float BALL_RADIUS = PhysicsGeometry::ballRadius;
    const float BALL_FRICTION = 120.0f;   // Antes 2 px/frame por segundo
    const float CROSSBAR_PUSH = 120.0f;   // Empujon si la pelota se queda parada en el larguero (antes 2 px/frame)

    // Restitucion (e) de cada choque: 1 = rebote perfecto, 0 = no rebota
    const float E_GROUND = 0.6f;
    const float E_WALL = 0.7f;
    const float E_CROSSBAR = 0.8f;
    const float E_PLAYER = 0.8f;
    const float E_BALLS = 0.8f;    // Entre las dos pelotas del Multibalón

    const int COUNTDOWN_SECONDS = 5; // Últimos segundos del partido que suenan

    const float GIANT_HEAD_SCALE = 1.5f;

    // Cuánto ha cambiado la velocidad en un choque: sirve para saber lo fuerte que ha sido
    float impactSpeed(Vector2 before, Vector2 after)
    {
        return std::hypot(after.x - before.x, after.y - before.y);
    }

    // Menú de pausa
    enum PauseOption { PAUSE_CONTINUE = 0, PAUSE_FORFEIT_P1, PAUSE_FORFEIT_P2, PAUSE_OPTION_COUNT };
    const char* const PAUSE_LABELS[PAUSE_OPTION_COUNT] = {
        "CONTINUAR",
        "ABANDONA EL JUGADOR 1",
        "ABANDONA EL JUGADOR 2"
    };
    const float PAUSE_OPTION_WIDTH = 440.0f;
    const float PAUSE_OPTION_HEIGHT = 52.0f;
    const float PAUSE_FIRST_OPTION_Y = 300.0f;
    const float PAUSE_OPTION_GAP = 66.0f;

    Rectangle pauseOptionBounds(int option)
    {
        return { 540.0f - PAUSE_OPTION_WIDTH / 2.0f,
                 PAUSE_FIRST_OPTION_Y + option * PAUSE_OPTION_GAP,
                 PAUSE_OPTION_WIDTH, PAUSE_OPTION_HEIGHT };
    }
}

// Constructor: Inicializamos el marcador a 0
MainGameState::MainGameState(StadiumId stadium)
    : stadium(stadium), goalBannerTimer(0.0f),
      goalBannerText(""), goalBannerColor(BLACK), debugEnabled(false),
      trajectoryEnabled(false), lastDeltaTime(1.0f / 60.0f)
{
}

// Método privado para colocar jugadores y pelota en posición de saque
void MainGameState::resetPositions()
{
    this->player1.body.setRectangleBody(PLAYER_WIDTH, PLAYER_HEIGHT);
    this->player2.body.setRectangleBody(PLAYER_WIDTH, PLAYER_HEIGHT);
    // Las posiciones de Body son el CENTRO del cuerpo (esquina + mitad del tamaño)

    // Jugador 1 (Izquierda): esquina en (100, 520)
    this->player1.body.setPosition(100.f + PLAYER_WIDTH / 2, 520.f + PLAYER_HEIGHT / 2);
    this->player1.body.setVelocity(0.f, 0.f);
    this->player1.isGrounded = true;
    this->player1.isFacingRight = true;
    this->player1.kickTimer = 0.0f;
    this->player1.kickCooldown = 0.0f;

    // Jugador 2 (Derecha): esquina en (830, 520)
    this->player2.body.setPosition(830.f + PLAYER_WIDTH / 2, 520.f + PLAYER_HEIGHT / 2);
    this->player2.body.setVelocity(0.f, 0.f);
    this->player2.isGrounded = true;
    this->player2.isFacingRight = false;
    this->player2.kickTimer = 0.0f;
    this->player2.kickCooldown = 0.0f;

    // Pelota en el centro de la pantalla (1080 / 2 = 540)
    this->ball.setPosition(540.f, 400.f);
    this->ball.setVelocity(0.f, 0.f);

    // Cada saque empieza con el objeto disponible y sin ralentizacion.
    this->powerUp.reset();
    this->multiBall.reset();
}

void MainGameState::init()
{
    // Las texturas se cargan una vez al empezar la partida, no cada fotograma.
    this->player1.texture = ResourcesManager::instance().getPlayerTexture(1);
    this->player2.texture = ResourcesManager::instance().getPlayerTexture(2);
    this->ballTexture = ResourcesManager::instance().getTexture("sprites/ball.png");
    this->goalNetTexture = ResourcesManager::instance().getTexture("sprites/goal_net.png");
    this->goalCrossbarTexture = ResourcesManager::instance().getTexture("sprites/goal_crossbar.png");

    // Sprites del estadio elegido (los estadios sin sprites usan un dibujo sencillo)
    const StadiumInfo& stadiumInfo = Stadiums::get(this->stadium);
    if (stadiumInfo.backgroundSprite != nullptr)
    {
        this->stadiumTexture = ResourcesManager::instance().getTexture(stadiumInfo.backgroundSprite);
    }
    if (stadiumInfo.grassSprite != nullptr)
    {
        this->grassTexture = ResourcesManager::instance().getTexture(stadiumInfo.grassSprite);
    }
    this->crowd.init(stadiumInfo.crowdZones, stadiumInfo.crowdZoneCount,
                  stadiumInfo.crowdShirts, stadiumInfo.crowdShirtCount,
                  stadiumInfo.crowdBaseSprite, stadiumInfo.crowdShirtSprite,
                  stadiumInfo.crowdAltBaseSprite, stadiumInfo.crowdAltShirtSprite,
                  stadiumInfo.crowdOccupancy, stadiumInfo.crowdMinGap, stadiumInfo.crowdMaxGap);
    this->icyGround = stadiumInfo.icyGround;

    // Reseteamos el marcador
    this->rules.reset();

    // Cuerpos fisicos
    // Pelota: DYNAMIC, le afectan los choques
    this->ball.setCircleBody(BALL_RADIUS);
    this->ball.setBodyType(Body::bodyType::DYNAMIC);
    this->ball.setMass(1.0f);

    // Jugadores: ANIMATED, se mueven con el teclado pero la pelota no los empuja (invMass = 0)
    this->player1.body.setRectangleBody(PLAYER_WIDTH, PLAYER_HEIGHT);
    this->player1.body.setBodyType(Body::bodyType::ANIMATED);
    this->player2.body.setRectangleBody(PLAYER_WIDTH, PLAYER_HEIGHT);
    this->player2.body.setBodyType(Body::bodyType::ANIMATED);

    // Configuración de dimensiones para las porterías
    float goalWidth = 80.0f;
    float goalHeight = 150.0f;
    float crossbarThickness = 12.0f;
    float goalTop = GROUND_Y - goalHeight;

    // Portería Izquierda (J1)
    this->goalP1.netArea = { 0.0f, goalTop, goalWidth, goalHeight };
    this->goalP1.crossbar.setRectangleBody(goalWidth, crossbarThickness);
    this->goalP1.crossbar.setBodyType(Body::bodyType::STATIC);
    this->goalP1.crossbar.setPosition(goalWidth / 2, goalTop + crossbarThickness / 2);

    // Portería Derecha (J2)
    this->goalP2.netArea = { FIELD_WIDTH - goalWidth, goalTop, goalWidth, goalHeight };
    this->goalP2.crossbar.setRectangleBody(goalWidth, crossbarThickness);
    this->goalP2.crossbar.setBodyType(Body::bodyType::STATIC);
    this->goalP2.crossbar.setPosition(FIELD_WIDTH - goalWidth / 2, goalTop + crossbarThickness / 2);

    // Colocamos las entidades en posición de saque
    resetPositions();

    // Inicializamos el temporizador y cartel de gol
    this->goalBannerTimer = 0.0f;
    this->goalBannerText = "";
    this->goalBannerColor = BLACK;

    this->lastTickSecond = COUNTDOWN_SECONDS + 1;
    SoundManager::instance().startCrowd();
    SoundManager::instance().play(SoundId::Whistle);
}

void MainGameState::handleInput()
{
    // Esc abre y cierra el menú de pausa
    if (IsKeyPressed(KEY_ESCAPE))
    {
        setPaused(!paused);
        pauseSelection = PAUSE_CONTINUE;
        return;
    }

    if (paused)
    {
        handlePauseInput();
        return; // Con el juego en pausa los jugadores no se mueven
    }

    if (IsKeyPressed(KEY_F1))
    {
        debugEnabled = !debugEnabled;
        if (!debugEnabled)
        {
            trajectoryEnabled = false;
        }
    }

    if (debugEnabled && IsKeyPressed(KEY_F2))
    {
        trajectoryEnabled = !trajectoryEnabled;
    }

    Vector2& vel1 = player1.body.getVelocity();
    Vector2& vel2 = player2.body.getVelocity();

    // Si se está celebrando un gol, bloqueamos las entradas de los jugadores
    if (this->goalBannerTimer > 0.0f)
    {
        vel1.x = 0.0f;
        vel2.x = 0.0f;
        return;
    }

    const bool freezeActive = powerUp.isActive(PowerUpType::FreezeOpponent);
    const bool p1Frozen = freezeActive && powerUp.getOwner() == 2;
    const bool p2Frozen = freezeActive && powerUp.getOwner() == 1;

    // Player 1
    if (p1Frozen)
    {
        vel1.x = 0.0f;
    }
    else
    {
        int direction1 = 0; // -1 izquierda, 1 derecha, 0 quieto
        if (IsKeyDown(KEY_A))
        {
            direction1 = -1;
        }
        else if (IsKeyDown(KEY_D))
        {
            direction1 = 1;
        }
        moveHorizontally(vel1, direction1);

        // Salto: Solo si presiona W Y está en el suelo
        if (IsKeyPressed(KEY_W) && player1.isGrounded)
        {
            vel1.y = JUMP_SPEED;
            player1.isGrounded = false; // Bloqueamos saltar en el aire
        }

        if (IsKeyPressed(KEY_SPACE) && player1.kickCooldown <= 0.0f)
        {
            player1.kickTimer = 0.18f;     // El pie saldrá durante 0.18 segundos
            player1.kickCooldown = 0.35f;  // Hay que esperar 0.35s para volver a chutar
        }
    }

    // Player 2
    if (p2Frozen)
    {
        vel2.x = 0.0f;
    }
    else
    {
        int direction2 = 0;
        if (IsKeyDown(KEY_LEFT))
        {
            direction2 = -1;
        }
        else if (IsKeyDown(KEY_RIGHT))
        {
            direction2 = 1;
        }
        moveHorizontally(vel2, direction2);

        // Salto: Solo si presiona UP Y está en el suelo
        if (IsKeyPressed(KEY_UP) && player2.isGrounded)
        {
            vel2.y = JUMP_SPEED;
            player2.isGrounded = false; // Bloqueamos saltar en el aire
        }

        if (IsKeyPressed(KEY_L) && player2.kickCooldown <= 0.0f)
        {
            player2.kickTimer = 0.18f;
            player2.kickCooldown = 0.35f;
        }
    }
}

// Mueve al jugador en horizontal segun la tecla pulsada (direction: -1, 0 o 1).
// En suelo normal la velocidad cambia de golpe. En HIELO se acerca poco a poco a la velocidad
// objetivo: acelera con ICE_ACCELERATION y, si no se pulsa nada, frena despacio con ICE_FRICTION (patina).
void MainGameState::moveHorizontally(Vector2& velocity, int direction)
{
    const float targetSpeed = direction * PLAYER_SPEED;
    if (!icyGround)
    {
        velocity.x = targetSpeed;
        return;
    }

    // Uso GetFrameTime() porque handleInput no recibe el delta time
    const float rate = (direction != 0) ? ICE_ACCELERATION : ICE_FRICTION;
    const float maxChange = rate * GetFrameTime(); // Lo maximo que puede cambiar la velocidad este fotograma
    if (velocity.x < targetSpeed)
    {
        velocity.x = std::min(velocity.x + maxChange, targetSpeed); // min/max para no pasarnos del objetivo
    }
    else
    {
        velocity.x = std::max(velocity.x - maxChange, targetSpeed);
    }
}

void MainGameState::setPaused(bool value)
{
    paused = value;
    SoundManager::instance().setCrowdPaused(value);
    SoundManager::instance().play(SoundId::MenuSelect);
}

// Navegación del menú de pausa con teclado (flechas o W/S + Enter/Espacio) o ratón
void MainGameState::handlePauseInput()
{
    const int previousSelection = pauseSelection;

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
    {
        pauseSelection = (pauseSelection + PAUSE_OPTION_COUNT - 1) % PAUSE_OPTION_COUNT;
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
    {
        pauseSelection = (pauseSelection + 1) % PAUSE_OPTION_COUNT;
    }

    const Vector2 mouse = Screen::mousePosition();
    for (int option = 0; option < PAUSE_OPTION_COUNT; ++option)
    {
        if (CheckCollisionPointRec(mouse, pauseOptionBounds(option)))
        {
            // Solo seguimos al ratón si se mueve, para no pisar la elección con teclado
            if (GetMouseDelta().x != 0.0f || GetMouseDelta().y != 0.0f)
            {
                pauseSelection = option;
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                choosePauseOption(option);
                return;
            }
        }
    }

    if (pauseSelection != previousSelection)
    {
        SoundManager::instance().play(SoundId::MenuMove);
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))
    {
        choosePauseOption(pauseSelection);
    }
}

// Quien abandona pierde: se pasa a la pantalla final indicando el ganador por abandono
void MainGameState::choosePauseOption(int option)
{
    if (option == PAUSE_CONTINUE)
    {
        setPaused(false);
        return;
    }

    const int winner = (option == PAUSE_FORFEIT_P1) ? 2 : 1;
    this->state_machine->add_state(
        std::make_unique<GameOverState>(rules.getScoreP1(), rules.getScoreP2(), stadium, winner), true);
}

// Colisión del jugador con el suelo y con los bordes de la pantalla
void MainGameState::keepPlayerInField(Player& player)
{
    Vector2& pos = player.body.getPosition();
    Vector2& vel = player.body.getVelocity();
    float halfWidth = player.body.getWidth() / 2;
    float halfHeight = player.body.getHeight() / 2;

    // Suelo
    if (pos.y + halfHeight >= GROUND_Y) {
        pos.y = GROUND_Y - halfHeight;
        vel.y = 0.0f;
        player.isGrounded = true;
    }

    // Límites de pantalla: evita que el jugador se salga por los extremos
    if (pos.x - halfWidth < 0.0f) pos.x = halfWidth;
    if (pos.x + halfWidth > FIELD_WIDTH) pos.x = FIELD_WIDTH - halfWidth;
}

// Choque de la pelota contra un rectángulo (jugador o larguero) usando nuestras fisicas
Collision::Contact MainGameState::collideBallWith(
    Body& circle,
    Body& other,
    float restitution
)
{
    Collision::Contact contact = Collision::detectCircleAABB(circle, other);
    Collision::resolveContact(circle, other, contact, restitution);
    return contact;
}

void MainGameState::updateKickTimers(Player& player, float deltaTime)
{
    player.kickTimer -= deltaTime;
    if (player.kickTimer < 0.0f)
    {
        player.kickTimer = 0.0f;
    }

    player.kickCooldown -= deltaTime;
    if (player.kickCooldown < 0.0f)
    {
        player.kickCooldown = 0.0f;
    }
}

bool MainGameState::kickBall(Player& player, Body& targetBall)
{
    if (player.kickTimer <= 0.0f)
    {
        return false;
    }

    Rectangle foot = player.getFootRect();
    if (!CheckCollisionCircleRec(targetBall.getPosition(), targetBall.getRadius(), foot))
    {
        return false;
    }

    const int playerNumber = (&player == &player1) ? 1 : 2;
    const bool hasSuperKick = powerUp.isActive(PowerUpType::SuperKick) &&
                              powerUp.getOwner() == playerNumber;

    float horizontalSpeed = hasSuperKick ? 880.0f : 550.0f;
    float verticalSpeed   = hasSuperKick ? -460.0f : -380.0f;
    if (!player.isFacingRight)
    {
        horizontalSpeed = -horizontalSpeed;
    }

    // El power-up ya ralentiza el movimiento mediante ballDeltaTime.
    targetBall.setVelocity(horizontalSpeed, verticalSpeed);
    player.kickTimer = 0.0f;
    SoundManager::instance().play(hasSuperKick ? SoundId::SuperKick : SoundId::Kick);
    return true;
}

void MainGameState::update(float deltaTime)
{
    // En pausa se congela todo: reloj, físicas y cartel de gol
    if (paused)
    {
        return;
    }

    lastDeltaTime = deltaTime;

    // El público se anima siempre, también durante el cartel de gol (lo celebra)
    this->crowd.update(deltaTime, this->goalBannerTimer > 0.0f);

    // Si hay un gol reciente, gestionamos la pausa para la celebración
    if (this->goalBannerTimer > 0.0f)
    {
        this->goalBannerTimer -= deltaTime;
        if (this->goalBannerTimer <= 0.0f)
        {
            this->goalBannerTimer = 0.0f;
            resetPositions();
            SoundManager::instance().play(SoundId::Whistle);
        }
        return; // Durante el cartel de gol se pausa la simulación
    }

    if (this->rules.update(deltaTime))
    {
        // Cuando se agota el tiempo, cambiamos a GameOverState pasando los marcadores
        this->state_machine->add_state(std::make_unique<GameOverState>(rules.getScoreP1(), rules.getScoreP2(), stadium), true);
        return;
    }

    // Cuenta atrás: un aviso por cada uno de los últimos segundos
    const int secondsLeft = static_cast<int>(std::ceil(rules.getTimeLeft()));
    if (secondsLeft < lastTickSecond)
    {
        lastTickSecond = secondsLeft;
        SoundManager::instance().play(SoundId::Tick);
    }

    // 1. Gravedad y movimiento de los jugadores con el tiempo normal.
    this->physics.Gravity(this->player1.body.getVelocity().y, deltaTime);
    this->physics.Gravity(this->player2.body.getVelocity().y, deltaTime);

    // Las patadas conservan sus tiempos normales aunque la pelota vaya lenta.
    updateKickTimers(player1, deltaTime);
    updateKickTimers(player2, deltaTime);

    // 2. Integración del movimiento de los jugadores.
    this->physics.Integrate(this->player1.body, deltaTime);
    this->physics.Integrate(this->player2.body, deltaTime);

    // 3. Colisión de Jugadores con el Suelo
    keepPlayerInField(this->player1);
    keepPlayerInField(this->player2);

    // === COLISIÓN ENTRE JUGADORES (Ajustada al área real de los rectángulos) ===
    // Solo colisionan si sus cajas (X e Y) se tocan realmente en el espacio
    Rectangle player1Rect = player1.body.getRect();
    Rectangle player2Rect = player2.body.getRect();
    if (CheckCollisionRecs(player1Rect, player2Rect)) {
        Vector2& pos1 = player1.body.getPosition();
        Vector2& pos2 = player2.body.getPosition();
        Vector2& vel1 = player1.body.getVelocity();
        Vector2& vel2 = player2.body.getVelocity();

        float overlapX = (player1Rect.x < player2Rect.x)
            ? (player1Rect.x + player1Rect.width - player2Rect.x)
            : (player2Rect.x + player2Rect.width - player1Rect.x);

        float overlapY = (player1Rect.y < player2Rect.y)
            ? (player1Rect.y + player1Rect.height - player2Rect.y)
            : (player2Rect.y + player2Rect.height - player1Rect.y);

        // Si el choque es lateral (horizontal)
        if (overlapX < overlapY) {
            if (pos1.x < pos2.x) {
                pos1.x -= overlapX / 2.0f;
                pos2.x += overlapX / 2.0f;
                if (vel1.x > 0.0f) vel1.x = 0.0f;
                if (vel2.x < 0.0f) vel2.x = 0.0f;
            } else {
                pos1.x += overlapX / 2.0f;
                pos2.x -= overlapX / 2.0f;
                if (vel1.x < 0.0f) vel1.x = 0.0f;
                if (vel2.x > 0.0f) vel2.x = 0.0f;
            }
        } else {
            // Si el choque es vertical (uno aterriza sobre el otro)
            if (pos1.y < pos2.y) {
                pos1.y -= overlapY;
                vel1.y = 0.0f;
                player1.isGrounded = true;
            } else {
                pos2.y -= overlapY;
                vel2.y = 0.0f;
                player2.isGrounded = true;
            }
        }

        // El empujón puede haber sacado a alguno de la pantalla
        keepPlayerInField(this->player1);
        keepPlayerInField(this->player2);
    }

    // Solo los jugadores pueden recoger el objeto; la pelota lo atraviesa.
    if (powerUp.tryCollect(player1.body, 1) || powerUp.tryCollect(player2.body, 2))
    {
        playPickupSound();
    }

    // El efecto ralentiza toda la simulacion de la pelota, incluidos sus rebotes.
    // No multiplicamos su velocidad cada fotograma para evitar que se detenga.
    float ballDeltaTime = powerUp.getBallDeltaTime(deltaTime);
    powerUp.update(deltaTime);
    multiBall.update(powerUp);

    // Cabeza gigante: el dueño crece x1.5 durante 5 s manteniendo los pies en su sitio
    const bool giantActive = powerUp.isActive(PowerUpType::GiantHead);
    const int giantOwner = giantActive ? powerUp.getOwner() : 0;

    auto applySize = [](Player& player, float scale) {
        const float newWidth = PLAYER_WIDTH * scale;
        const float newHeight = PLAYER_HEIGHT * scale;
        if (std::fabs(player.body.getHeight() - newHeight) > 0.01f)
        {
            const float bottomY = player.body.getPosition().y + player.body.getHeight() / 2.0f;
            player.body.setRectangleBody(newWidth, newHeight);
            player.body.getPosition().y = bottomY - newHeight / 2.0f;
        }
    };

 applySize(player1, (giantOwner == 1) ? GIANT_HEAD_SCALE : 1.0f);
 applySize(player2, (giantOwner == 2) ? GIANT_HEAD_SCALE : 1.0f);

    // 4-6. Movimiento de las pelotas y rebotes con el campo
    moveBall(this->ball, ballDeltaTime);
    if (multiBall.isActive())
    {
        moveBall(multiBall.getBall(), ballDeltaTime);

        // Las dos pelotas también chocan entre sí
        Collision::Contact contact = Collision::detectCircles(this->ball, multiBall.getBall());
        Collision::resolveContact(this->ball, multiBall.getBall(), contact, E_BALLS);
    }

    // 7. Gol con cualquiera de las dos pelotas
    if (checkGoal(this->ball) || (multiBall.isActive() && checkGoal(multiBall.getBall())))
    {
        return;
    }

    // 8-9. Jugadores contra las pelotas
    hitBallWithPlayers(this->ball);
    if (multiBall.isActive())
    {
        hitBallWithPlayers(multiBall.getBall());
    }
}

void MainGameState::playPickupSound()
{
    const bool freeze = powerUp.getActiveType() == PowerUpType::FreezeOpponent;
    SoundManager::instance().play(freeze ? SoundId::Freeze : SoundId::PowerUp);
}

void MainGameState::moveBall(Body& movingBall, float deltaTime)
{
    Vector2& ballPos = movingBall.getPosition();
    Vector2& ballVel = movingBall.getVelocity();
    float ballRadius = movingBall.getRadius();

    this->physics.Gravity(ballVel.y, deltaTime);
    this->physics.ApplyFriction(ballVel.x, BALL_FRICTION, deltaTime);
    this->physics.Integrate(movingBall, deltaTime);

    const Vector2 velocityBeforeField = ballVel;

    // 4. Colisión de Pelota con el Suelo
    if (ballPos.y + ballRadius >= GROUND_Y) {
        ballPos.y = GROUND_Y - ballRadius;
        ballVel.y = -ballVel.y * E_GROUND; // Rebote elástico
    }

    // 5. Colisión con Paredes Laterales (Solo por encima del larguero)
    if (ballPos.x - ballRadius <= 0 && ballPos.y < goalP1.netArea.y) {
        ballPos.x = ballRadius;
        ballVel.x = -ballVel.x * E_WALL;
    }
    if (ballPos.x + ballRadius >= FIELD_WIDTH && ballPos.y < goalP2.netArea.y) {
        ballPos.x = FIELD_WIDTH - ballRadius;
        ballVel.x = -ballVel.x * E_WALL;
    }

    SoundManager::instance().playBounce(impactSpeed(velocityBeforeField, ballVel));

    // 6. Rebote en Largueros (con nuestras fisicas: rebota bien por arriba, por abajo y por el lado)
    const Vector2 velocityBeforePosts = ballVel;
    Collision::Contact crossbarContact = collideBallWith(
        movingBall,
        goalP1.crossbar,
        E_CROSSBAR
    );
    // Si la pelota está encima (normal hacia arriba) y casi parada, la empujamos hacia el campo
    if (crossbarContact.isColliding && crossbarContact.normal.y < -0.5f && fabsf(ballVel.x) < 30.0f)
        ballVel.x = CROSSBAR_PUSH;

    crossbarContact = collideBallWith(
        movingBall,
        goalP2.crossbar,
        E_CROSSBAR
    );
    if (crossbarContact.isColliding && crossbarContact.normal.y < -0.5f && fabsf(ballVel.x) < 30.0f)
        ballVel.x = -CROSSBAR_PUSH;

    const float postImpact = impactSpeed(velocityBeforePosts, ballVel);
    if (postImpact > 150.0f)
    {
        SoundManager::instance().play(SoundId::Post, std::min(postImpact / 900.0f, 0.8f));
    }
}

bool MainGameState::checkGoal(const Body& scoringBall)
{
    // 7. Detección de Gol
    if (CheckCollisionPointRec(scoringBall.getPosition(), goalP1.netArea)) {
        this->rules.addGoal(2);
        this->goalBannerTimer = 1.5f;
        SoundManager::instance().play(SoundId::Goal);
        this->goalBannerText = "¡GOL DEL JUGADOR 2!";
        this->goalBannerColor = Theme::PLAYER_2;
        std::cout << "¡GOL DEL JUGADOR 2! Marcador: " << rules.getScoreP1() << " - " << rules.getScoreP2() << std::endl;
        return true;
    }

    if (CheckCollisionPointRec(scoringBall.getPosition(), goalP2.netArea)) {
        this->rules.addGoal(1);
        this->goalBannerTimer = 1.5f;
        SoundManager::instance().play(SoundId::Goal);
        this->goalBannerText = "¡GOL DEL JUGADOR 1!";
        this->goalBannerColor = Theme::PLAYER_1;
        std::cout << "¡GOL DEL JUGADOR 1! Marcador: " << rules.getScoreP1() << " - " << rules.getScoreP2() << std::endl;
        return true;
    }

    return false;
}

void MainGameState::hitBallWithPlayers(Body& targetBall)
{
    // 8. Colisiones Pelota - Jugadores (pasos del png: normal, velocidad relativa, rebote con e)
    const Vector2 velocityBefore = targetBall.getVelocity();
    collideBallWith(targetBall, this->player1.body, E_PLAYER);
    collideBallWith(targetBall, this->player2.body, E_PLAYER);
    SoundManager::instance().playBounce(impactSpeed(velocityBefore, targetBall.getVelocity()));

    // 9. Impacto de las patadas con la pelota.
    kickBall(player1, targetBall);
    kickBall(player2, targetBall);
}

void MainGameState::render()
{
    Screen::begin();
    ClearBackground(RAYWHITE);

    renderField();
    crowd.render();

    // Porterías (Redes y Largueros). La derecha es la izquierda volteada.
    renderGoal(goalP1, false);
    renderGoal(goalP2, true);

    renderPowerUp();

    // Jugadores y Pelota
    // Jugadores y Pelota
// Jugadores y Pelota
    renderPlayer(player1);
    renderPlayer(player2);

    const bool freezeActive = powerUp.isActive(PowerUpType::FreezeOpponent);
    if (freezeActive)
    {
        const Player& frozenPlayer = (powerUp.getOwner() == 1) ? player2 : player1;
        Rectangle iceBox = frozenPlayer.body.getRect();
        iceBox.x -= 4.0f;
        iceBox.y -= 4.0f;
        iceBox.width += 8.0f;
        iceBox.height += 8.0f;

        DrawRectangleRounded(iceBox, 0.2f, 6, Fade({ 110, 225, 255, 255 }, 0.45f));
        DrawRectangleRoundedLinesEx(iceBox, 0.2f, 6, 2.5f, { 210, 248, 255, 255 });
        // Destellos diagonales de hielo
        DrawLineEx({ iceBox.x + 8.0f, iceBox.y + 14.0f },
                   { iceBox.x + 22.0f, iceBox.y + 6.0f }, 2.0f, WHITE);
        DrawLineEx({ iceBox.x + iceBox.width - 24.0f, iceBox.y + iceBox.height - 10.0f },
                   { iceBox.x + iceBox.width - 8.0f, iceBox.y + iceBox.height - 20.0f }, 2.0f, WHITE);
    }

    const Vector2 ballPos = ball.getPosition();
    const float r = ball.getRadius();

    if (powerUp.isActive(PowerUpType::SlowBall))
    {
        DrawCircleV(ballPos, r + 3.0f, Fade(VIOLET, 0.6f));
        renderBallSprite(ballPos, { 205, 165, 255, 255 }); // Pelota lenta: teñida de violeta
    }
    else if (this->stadium == StadiumId::Lunar)
    {
        // Bola de plasma morada/rosa neón con halo y núcleo brillante
        const float pulse = 1.0f + 0.08f * std::sin(static_cast<float>(GetTime()) * 10.0f);
        DrawCircleV(ballPos, r * 1.25f * pulse, Fade({ 235, 65, 215, 255 }, 0.25f));
        DrawCircleV(ballPos, r, { 135, 25, 195, 255 });
        DrawCircleV(ballPos, r * 0.72f, { 245, 70, 210, 255 });

        // Nodos de plasma orbitando alrededor del núcleo
        const float spin = ballPos.x * 0.05f + static_cast<float>(GetTime()) * 4.0f;
        for (int i = 0; i < 3; ++i)
        {
            float angle = spin + i * 2.094f;
            Vector2 spark = {
                ballPos.x + std::cos(angle) * (r * 0.55f),
                ballPos.y + std::sin(angle) * (r * 0.55f)
            };
            DrawCircleV(spark, r * 0.20f, { 255, 185, 245, 240 });
        }

        // Núcleo incandescente y borde rosa eléctrico
        DrawCircleV(ballPos, r * 0.34f, { 255, 235, 255, 255 });
        DrawCircleLinesV(ballPos, r, { 255, 110, 235, 255 });
    }
    else
    {
        renderBallSprite(ballPos, WHITE);
    }
    if (multiBall.isActive())
    {
        // El borde naranja la distingue de la pelota original
        const Body& extraBall = multiBall.getBall();
        DrawCircleV(extraBall.getPosition(), extraBall.getRadius() + 3.0f, ORANGE);
        renderBallSprite(extraBall.getPosition(), WHITE);
    }

    const bool p1SuperKick = powerUp.isActive(PowerUpType::SuperKick) && powerUp.getOwner() == 1;
    const bool p2SuperKick = powerUp.isActive(PowerUpType::SuperKick) && powerUp.getOwner() == 2;

    // Pie Jugador 1: Brilla en dorado/rojo si tiene Súper Patada, o naranja al chutar
    Color footColor1 = (player1.kickTimer > 0.0f) ? ORANGE : (p1SuperKick ? GOLD : DARKGRAY);
    DrawRectangleRec(player1.getFootRect(), footColor1);
    if (p1SuperKick)
    {
        DrawRectangleLinesEx(player1.getFootRect(), 2.0f, RED);
    }

    // Pie Jugador 2
    Color footColor2 = (player2.kickTimer > 0.0f) ? ORANGE : (p2SuperKick ? GOLD : DARKGRAY);
    DrawRectangleRec(player2.getFootRect(), footColor2);
    if (p2SuperKick)
    {
        DrawRectangleLinesEx(player2.getFootRect(), 2.0f, RED);
    }

    renderHud();

    if (debugEnabled)
    {
        renderDebug();
    }

    if (this->goalBannerTimer > 0.0f)
    {
        renderGoalBanner();
    }

    if (paused)
    {
        renderPauseMenu();
    }

    Screen::end();
}

// Marcador, reloj y aviso del power-up. El panel lleva su propio fondo,
// así que se lee igual en todos los estadios.
void MainGameState::renderHud()
{
    const Color accent = Stadiums::get(stadium).accent;

    Theme::panel({ 320.0f, 18.0f, 440.0f, 78.0f });
    DrawRectangle(332, 30, 64, 54, Theme::PLAYER_1);
    DrawRectangle(684, 30, 64, 54, Theme::PLAYER_2);
    Theme::textCentered("J1", 364.0f, 33.0f, 46.0f, WHITE);
    Theme::textCentered("J2", 716.0f, 33.0f, 46.0f, WHITE);
    Theme::textCentered(std::to_string(rules.getScoreP1()), 434.0f, 22.0f, 72.0f, Theme::TEXT);
    Theme::textCentered(std::to_string(rules.getScoreP2()), 646.0f, 22.0f, 72.0f, Theme::TEXT);

    const int timeLeft = (int)rules.getTimeLeft();
    const Color timerColor = (rules.getTimeLeft() <= 10.0f) ? RED : accent; // Rojo en los últimos 10 segundos
    Theme::textCentered(TextFormat("%02d:%02d", timeLeft / 60, timeLeft % 60),
                        Theme::CENTER_X, 32.0f, 50.0f, timerColor);

    // Aviso: el efecto en marcha o, si no hay, el objeto que se puede recoger
    std::string notice;
    Color noticeColor = Theme::EDGE;
    if (powerUp.getRemainingTime() > 0.0f)
    {
        const PowerUpInfo& info = PowerUp::getInfo(powerUp.getActiveType());
        notice = TextFormat("%s  %.1f s", info.name, powerUp.getRemainingTime());
        noticeColor = info.color;
    }
    else if (powerUp.isAvailable())
    {
        const PowerUpInfo& info = PowerUp::getInfo(powerUp.getType());
        notice = TextFormat("Salta para recoger: %s", info.name);
        noticeColor = info.color;
    }
    if (!notice.empty())
    {
        const float size = 28.0f;
        const float width = Theme::textWidth(notice, size) + 48.0f;
        Theme::panel({ Theme::CENTER_X - width / 2.0f, 106.0f, width, 38.0f }, noticeColor);
        Theme::textCentered(notice, Theme::CENTER_X, 111.0f, size, Theme::TEXT);
    }
}

// Cartel temporal de ¡GOL!, con el color del goleador
void MainGameState::renderGoalBanner()
{
    const float size = 68.0f;
    const float width = Theme::textWidth(goalBannerText, size) + 80.0f;
    Theme::panel({ Theme::CENTER_X - width / 2.0f, 250.0f, width, 100.0f }, WHITE, goalBannerColor);
    Theme::textCentered(goalBannerText, Theme::CENTER_X, 266.0f, size, WHITE);
}

// La pelota gira según avanza por el campo
void MainGameState::renderBallSprite(Vector2 position, Color tint)
{
    const float diameter = ball.getRadius() * 2.0f;
    const float rotation = position.x / ball.getRadius() * RAD2DEG;
    DrawTexturePro(ballTexture,
                   { 0.0f, 0.0f, (float)ballTexture.width, (float)ballTexture.height },
                   { position.x, position.y, diameter, diameter },
                   { diameter / 2.0f, diameter / 2.0f }, rotation, tint);
}

// Menú de pausa encima del partido congelado
void MainGameState::renderPauseMenu()
{
    Theme::dimScreen(0.72f);
    Theme::panel({ Theme::CENTER_X - 280.0f, 170.0f, 560.0f, 390.0f });
    Theme::textCentered("PAUSA", Theme::CENTER_X, 184.0f, 70.0f, Theme::TEXT);
    Theme::textCentered("Quien abandona pierde el partido", Theme::CENTER_X, 254.0f, 28.0f, Theme::TEXT_MUTED);

    const Color optionColors[PAUSE_OPTION_COUNT] = {
        Stadiums::get(stadium).accent, Theme::PLAYER_1, Theme::PLAYER_2
    };
    for (int option = 0; option < PAUSE_OPTION_COUNT; ++option)
    {
        Theme::button(pauseOptionBounds(option), PAUSE_LABELS[option],
                      optionColors[option], option == pauseSelection);
    }

    Theme::textCentered("ESC: CONTINUAR    FLECHAS / W-S: ELEGIR    ENTER: ACEPTAR",
                        Theme::CENTER_X, 514.0f, 24.0f, Theme::TEXT_MUTED);
}

void MainGameState::renderPlayer(const Player& player)
{
    Rectangle source = {0.0f, 0.0f, (float)player.texture.width, (float)player.texture.height};

    // El destino sigue siendo el cuerpo fisico: el dibujo no cambia las colisiones.
    DrawTexturePro(player.texture, source, player.body.getRect(),
                   {0.0f, 0.0f}, 0.0f, WHITE);
}

// Fondo y césped del estadio elegido. Si el estadio no tiene sprites
// se usa un dibujo sencillo: fondo claro y suelo verde liso.
void MainGameState::renderField()
{
    if (IsTextureValid(stadiumTexture))
    {
        // Fondo: desde arriba hasta el suelo
        DrawTexturePro(stadiumTexture,
                       {0.0f, 0.0f, (float)stadiumTexture.width, (float)stadiumTexture.height},
                       {0.0f, 0.0f, FIELD_WIDTH, GROUND_Y},
                       {0.0f, 0.0f}, 0.0f, WHITE);
    }

    if (IsTextureValid(grassTexture))
    {
        // Césped: desde el suelo hasta el borde inferior de la ventana
        DrawTexturePro(grassTexture,
                       {0.0f, 0.0f, (float)grassTexture.width, (float)grassTexture.height},
                       {0.0f, GROUND_Y, FIELD_WIDTH, Screen::HEIGHT - GROUND_Y},
                       {0.0f, 0.0f}, 0.0f, WHITE);
    }
    else
    {
        DrawRectangle(0, (int)GROUND_Y, (int)FIELD_WIDTH, 120, GREEN);
        DrawLine(0, (int)GROUND_Y, (int)FIELD_WIDTH, (int)GROUND_Y, DARKGREEN);
    }

    if (this->stadium == StadiumId::Lunar)
 {
     // Paleta integrada con los grises azulados y paneles de moon_background.png
     const Color hullDark    = { 28, 34, 48, 255 };
     const Color hullMid     = { 46, 55, 74, 255 };
     const Color hullLight   = { 78, 92, 118, 255 };
     const Color hullTrim    = { 125, 145, 178, 255 };
     const Color domeGlass   = { 70, 165, 235, 32 };
     const Color domeFrame   = { 105, 195, 255, 140 };
     const Color neonCyan    = { 80, 220, 255, 220 };
     const Color stepLight   = { 255, 200, 90, 180 };

     // 1. Cúpula presurizada trasera (techo transparente de la grada espacial)
     DrawRectangle(250, 326, 580, 24, domeGlass);
     DrawLine(250, 326, 830, 326, domeFrame);
     DrawLine(220, 350, 250, 326, domeFrame);
     DrawLine(860, 350, 830, 326, domeFrame);
     // Nervios estructurales de la cúpula
     for (int ribX = 330; ribX <= 750; ribX += 105)
     {
         DrawLine(ribX, 326, ribX, 350, domeFrame);
     }

     // 2. Torres laterales de iluminación y antenas con balizas parpadeantes
     const int towersX[2] = { 92, 968 };
     const bool blink = (static_cast<int>(GetTime() * 2.5) % 2) == 0;
     for (int i = 0; i < 2; ++i)
     {
         int tx = towersX[i];
         // Mástil metálico
         DrawRectangle(tx, 340, 20, 196, hullDark);
         DrawRectangleLines(tx, 340, 20, 196, hullLight);
         // Antena superior
         DrawLine(tx + 10, 314, tx + 10, 340, hullTrim);
         DrawCircle(tx + 10, 312, 4.0f, blink ? RED : MAROON);
         if (blink)
         {
             DrawCircle(tx + 10, 312, 8.0f, Fade(RED, 0.3f));
         }
         // Foco del estadio apuntando al campo
         DrawRectangle(tx + 3, 346, 14, 10, hullTrim);
         DrawRectangle(tx + 5, 348, 10, 6, { 220, 245, 255, 255 });
     }

     // 3. Cuatro niveles escalonados de grada con bisel superior iluminado
     const struct Tier { int x, y, w, h; } tiers[4] = {
         { 215, 350, 650, 40 },
         { 170, 390, 740, 40 },
         { 130, 430, 820, 40 },
         { 98,  470, 884, 46 }
     };

     for (int t = 0; t < 4; ++t)
     {
         const Tier& tr = tiers[t];
         Color body = (t % 2 == 0) ? hullDark : hullMid;
         DrawRectangle(tr.x, tr.y, tr.w, tr.h, body);
         // Borde superior iluminado (efecto 3D pixel-art)
         DrawRectangle(tr.x, tr.y, tr.w, 3, hullTrim);
         // Paneles verticales decorativos
         for (int px = tr.x + 40; px < tr.x + tr.w - 30; px += 70)
         {
             DrawLine(px, tr.y + 4, px, tr.y + tr.h - 2, hullLight);
         }
         // Barandilla de energía cian en el frente de cada nivel
         DrawLine(tr.x, tr.y + tr.h - 10, tr.x + tr.w, tr.y + tr.h - 10, neonCyan);
     }

     // 4. Pasillo central de escaleras (separa Ala Izquierda y Ala Derecha)
     DrawRectangle(522, 350, 36, 166, { 22, 26, 36, 255 });
     DrawLine(522, 350, 522, 516, hullTrim);
     DrawLine(558, 350, 558, 516, hullTrim);
     for (int sy = 358; sy < 512; sy += 10)
     {
         DrawRectangle(525, sy, 30, 3, hullLight);
         // Luces guía en los bordes de los escalones
         DrawPixel(524, sy, stepLight);
         DrawPixel(555, sy, stepLight);
     }

     // 5. Zócalo inferior estilo módulo lunar (a juego con el borde inferior de moon_background.png)
     DrawRectangle(92, 516, 896, 18, hullMid);
     DrawRectangleLines(92, 516, 896, 18, hullTrim);
     for (int bx = 120; bx <= 920; bx += 100)
     {
         DrawRectangle(bx, 522, 48, 6, hullDark);
         DrawLine(bx + 6, 525, bx + 42, 525, neonCyan);
     }
 }
}

// Dibuja la red y el larguero estirando cada textura sobre su rectángulo del juego.
// Las texturas solo son visuales: las colisiones siguen usando netArea y crossbar.
void MainGameState::renderGoal(const Goal& goal, bool flipHorizontal)
{
    // Un ancho de origen negativo hace que raylib dibuje la textura en espejo.
    const float direction = flipHorizontal ? -1.0f : 1.0f;

    Rectangle netSource = {
        0.0f, 0.0f,
        direction * (float)goalNetTexture.width, (float)goalNetTexture.height
    };
    DrawTexturePro(goalNetTexture, netSource, goal.netArea, {0.0f, 0.0f}, 0.0f, WHITE);

    Rectangle crossbarSource = {
        0.0f, 0.0f,
        direction * (float)goalCrossbarTexture.width, (float)goalCrossbarTexture.height
    };
    DrawTexturePro(goalCrossbarTexture, crossbarSource, goal.crossbar.getRect(),
                   {0.0f, 0.0f}, 0.0f, WHITE);
}

void MainGameState::renderPowerUpIcon(PowerUpType type, Vector2 position)
{
    switch (type)
    {
        case PowerUpType::SlowBall:
            // Dos barras de pausa: el objeto que frena la pelota.
            DrawRectangle((int)position.x - 7, (int)position.y - 8, 5, 16, WHITE);
            DrawRectangle((int)position.x + 2, (int)position.y - 8, 5, 16, WHITE);
            break;
        case PowerUpType::MultiBall:
            // Dos pelotas
            DrawCircle((int)position.x - 6, (int)position.y + 3, 6.0f, WHITE);
            DrawCircle((int)position.x + 6, (int)position.y - 3, 6.0f, BLACK);
            break;
        case PowerUpType::SuperKick:
            // Bota / destello potente
            DrawRectangle((int)position.x - 6, (int)position.y - 7, 6, 12, GOLD);
            DrawRectangle((int)position.x - 6, (int)position.y + 1, 13, 5, WHITE);
            break;
        case PowerUpType::FreezeOpponent:
            // Copo de nieve / cristal de hielo
            DrawLineEx({ position.x - 8.0f, position.y }, { position.x + 8.0f, position.y }, 2.5f, WHITE);
            DrawLineEx({ position.x, position.y - 8.0f }, { position.x, position.y + 8.0f }, 2.5f, WHITE);
            DrawLineEx({ position.x - 5.5f, position.y - 5.5f }, { position.x + 5.5f, position.y + 5.5f }, 2.0f, WHITE);
            DrawLineEx({ position.x - 5.5f, position.y + 5.5f }, { position.x + 5.5f, position.y - 5.5f }, 2.0f, WHITE);
            break;
        case PowerUpType::GiantHead:
         // Cabeza grande con dos pequeños puntos de ojos
         DrawCircle((int)position.x, (int)position.y, 9.0f, WHITE);
         DrawCircle((int)position.x - 3, (int)position.y - 1, 1.5f, BLACK);
         DrawCircle((int)position.x + 3, (int)position.y - 1, 1.5f, BLACK);
         break;
    }
}

void MainGameState::renderPowerUp()
{
    if (powerUp.isAvailable())
    {
        Vector2 position = powerUp.getPosition();
        const PowerUpInfo& info = PowerUp::getInfo(powerUp.getType());
        DrawCircleV(position, powerUp.getRadius() + 4.0f, Fade(info.color, 0.28f));
        DrawCircleV(position, powerUp.getRadius(), info.color);
        DrawCircleLinesV(position, powerUp.getRadius(), DARKPURPLE);
        renderPowerUpIcon(info.type, position);
    }
}

void MainGameState::renderDebug()
{
    if (trajectoryEnabled)
    {
        renderBallTrajectory();
    }

    Rectangle player1Bounds = player1.body.getRect();
    Rectangle player2Bounds = player2.body.getRect();
    Rectangle ballBounds = ball.getRect();
    Vector2 ballPosition = ball.getPosition();

    DebugDraw::box(player1Bounds, LIME);
    DebugDraw::box(player2Bounds, LIME);
    DebugDraw::box(player1.getFootRect(), ORANGE);
    DebugDraw::box(player2.getFootRect(), ORANGE);
    DebugDraw::box(ballBounds, GOLD);
    DrawCircleLinesV(ballPosition, ball.getRadius(), GRAY);

    if (powerUp.isAvailable())
    {
        Vector2 position = powerUp.getPosition();
        float radius = powerUp.getRadius();
        Rectangle bounds = {position.x - radius, position.y - radius, radius * 2.0f, radius * 2.0f};
        DebugDraw::box(bounds, VIOLET);
        DrawCircleLinesV(position, radius, DARKPURPLE);
    }

    DebugDraw::box(goalP1.netArea, PURPLE);
    DebugDraw::box(goalP2.netArea, PURPLE);
    DebugDraw::box(goalP1.crossbar.getRect(), ORANGE);
    DebugDraw::box(goalP2.crossbar.getRect(), ORANGE);

    DrawLineEx(
        {0.0f, GROUND_Y},
        {FIELD_WIDTH, GROUND_Y},
        2.0f,
        LIME
    );
    DrawLineEx(
        {0.0f, 0.0f},
        {0.0f, goalP1.netArea.y},
        2.0f,
        ORANGE
    );
    DrawLineEx(
        {FIELD_WIDTH, 0.0f},
        {FIELD_WIDTH, goalP2.netArea.y},
        2.0f,
        ORANGE
    );

    const float velocityScale = 0.08f;
    DebugDraw::arrow(
        PhysicsGeometry::center(player1Bounds),
        player1.body.getVelocity(),
        velocityScale,
        SKYBLUE
    );
    DebugDraw::arrow(
        PhysicsGeometry::center(player2Bounds),
        player2.body.getVelocity(),
        velocityScale,
        SKYBLUE
    );
    DebugDraw::arrow(
        ballPosition,
        ball.getVelocity(),
        velocityScale * powerUp.getBallSpeedFactor(),
        SKYBLUE
    );

    DrawCircleV(ballPosition, 3.0f, MAGENTA);
    const char* trajectoryMessage = trajectoryEnabled
        ? "F2: ocultar trayectoria"
        : "F2: mostrar trayectoria";
    DrawText("Modo depuracion: F1 para cerrar", 20, 100, 18, DARKGRAY);
    DrawText(trajectoryMessage, 20, 122, 18, DARKGRAY);
    if (trajectoryEnabled)
    {
        DrawText("Prediccion aproximada; jugadores inmoviles", 20, 144, 14, GRAY);
    }
    DrawText(TextFormat("Velocidad pelota: %.0f%%", powerUp.getBallSpeedFactor() * 100.0f),
             20, 166, 16, DARKPURPLE);
}

void MainGameState::renderBallTrajectory()
{
    Body predictedBall = ball;
    PowerUp predictedPowerUp = powerUp;
    Player stationaryPlayer1 = player1;
    Player stationaryPlayer2 = player2;
    stationaryPlayer1.body.setVelocity(0.0f, 0.0f);
    stationaryPlayer2.body.setVelocity(0.0f, 0.0f);

    float predictionDeltaTime = lastDeltaTime;
    if (predictionDeltaTime <= 0.0f)
    {
        predictionDeltaTime = 1.0f / 60.0f;
    }

    Vector2 previousPosition = predictedBall.getPosition();
    DrawCircleV(previousPosition, 3.0f, SKYBLUE);

    const int maximumSteps = 240;
    for (int step = 0; step < maximumSteps; step++)
    {
        updateKickTimers(stationaryPlayer1, predictionDeltaTime);
        updateKickTimers(stationaryPlayer2, predictionDeltaTime);

        Vector2& predictedVelocity = predictedBall.getVelocity();
        float ballDeltaTime = predictedPowerUp.getBallDeltaTime(predictionDeltaTime);
        physics.Gravity(predictedVelocity.y, ballDeltaTime);
        physics.ApplyFriction(predictedVelocity.x, BALL_FRICTION, ballDeltaTime);
        physics.Integrate(predictedBall, ballDeltaTime);
        predictedPowerUp.update(predictionDeltaTime);

        Vector2& predictedPosition = predictedBall.getPosition();
        const float ballRadius = predictedBall.getRadius();
        bool bounced = false;

        if (predictedPosition.y + ballRadius >= GROUND_Y)
        {
            predictedPosition.y = GROUND_Y - ballRadius;
            predictedVelocity.y = -predictedVelocity.y * E_GROUND;
            bounced = true;
        }

        if (predictedPosition.x - ballRadius <= 0.0f &&
            predictedPosition.y < goalP1.netArea.y)
        {
            predictedPosition.x = ballRadius;
            predictedVelocity.x = -predictedVelocity.x * E_WALL;
            bounced = true;
        }

        if (predictedPosition.x + ballRadius >= FIELD_WIDTH &&
            predictedPosition.y < goalP2.netArea.y)
        {
            predictedPosition.x = FIELD_WIDTH - ballRadius;
            predictedVelocity.x = -predictedVelocity.x * E_WALL;
            bounced = true;
        }

        Collision::Contact contact = collideBallWith(
            predictedBall,
            goalP1.crossbar,
            E_CROSSBAR
        );
        if (contact.isColliding)
        {
            bounced = true;
            if (contact.normal.y < -0.5f && fabsf(predictedVelocity.x) < 30.0f)
            {
                predictedVelocity.x = CROSSBAR_PUSH;
            }
        }

        contact = collideBallWith(
            predictedBall,
            goalP2.crossbar,
            E_CROSSBAR
        );
        if (contact.isColliding)
        {
            bounced = true;
            if (contact.normal.y < -0.5f && fabsf(predictedVelocity.x) < 30.0f)
            {
                predictedVelocity.x = -CROSSBAR_PUSH;
            }
        }

        Vector2 currentPosition = predictedBall.getPosition();
        DrawLineEx(previousPosition, currentPosition, 2.0f, Fade(SKYBLUE, 0.8f));
        if (step % 8 == 0)
        {
            DrawCircleV(currentPosition, 2.5f, SKYBLUE);
        }
        if (bounced)
        {
            DrawCircleV(currentPosition, 4.0f, ORANGE);
        }

        if (CheckCollisionPointRec(currentPosition, goalP1.netArea) ||
            CheckCollisionPointRec(currentPosition, goalP2.netArea))
        {
            DrawCircleV(currentPosition, 5.0f, GREEN);
            return;
        }

        Collision::Contact playerContact = Collision::detectCircleAABB(
            predictedBall,
            stationaryPlayer1.body
        );
        if (!playerContact.isColliding)
        {
            playerContact = Collision::detectCircleAABB(
                predictedBall,
                stationaryPlayer2.body
            );
        }
        if (playerContact.isColliding)
        {
            DrawCircleV(currentPosition, 5.0f, RED);
            return;
        }

        bool kicked = kickBall(stationaryPlayer1, predictedBall);
        if (kickBall(stationaryPlayer2, predictedBall))
        {
            kicked = true;
        }
        if (kicked)
        {
            DrawCircleV(currentPosition, 4.0f, ORANGE);
        }

        previousPosition = currentPosition;
    }

    DrawCircleV(previousPosition, 4.0f, GRAY);
}
