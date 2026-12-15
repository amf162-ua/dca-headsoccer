#include <MainGameState.hpp>
#include <GameOverState.hpp>
#include <StateMachine.hpp>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <raylib.h>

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

    // Menú de pausa
    enum PauseOption { PAUSE_CONTINUE = 0, PAUSE_FORFEIT_P1, PAUSE_FORFEIT_P2, PAUSE_OPTION_COUNT };
    const char* const PAUSE_LABELS[PAUSE_OPTION_COUNT] = {
        "CONTINUAR",
        "ABANDONA JUGADOR 1 (ROJO)",
        "ABANDONA JUGADOR 2 (AZUL)"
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
    this->hudFont = ResourcesManager::instance().getFont("fonts/DejaVuSans.ttf");
    this->goalNetTexture = ResourcesManager::instance().getTexture("sprites/goal_net.png");
    this->goalCrossbarTexture = ResourcesManager::instance().getTexture("sprites/goal_crossbar.png");

    // Sprites del estadio elegido (los estadios sin sprites usan el dibujo clásico)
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
    this->darkSky = stadiumInfo.darkSky;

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
}

void MainGameState::handleInput()
{
    // Esc abre y cierra el menú de pausa
    if (IsKeyPressed(KEY_ESCAPE))
    {
        paused = !paused;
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

// Navegación del menú de pausa con teclado (flechas o W/S + Enter/Espacio) o ratón
void MainGameState::handlePauseInput()
{
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
    {
        pauseSelection = (pauseSelection + PAUSE_OPTION_COUNT - 1) % PAUSE_OPTION_COUNT;
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
    {
        pauseSelection = (pauseSelection + 1) % PAUSE_OPTION_COUNT;
    }

    const Vector2 mouse = GetMousePosition();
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
        paused = false;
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
        }
        return; // Durante el cartel de gol se pausa la simulación
    }

    if (this->rules.update(deltaTime))
    {
        // Cuando se agota el tiempo, cambiamos a GameOverState pasando los marcadores
        this->state_machine->add_state(std::make_unique<GameOverState>(rules.getScoreP1(), rules.getScoreP2(), stadium), true);
        return;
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
    powerUp.tryCollect(player1.body, 1);
    powerUp.tryCollect(player2.body, 2);

    // El efecto ralentiza toda la simulacion de la pelota, incluidos sus rebotes.
    // No multiplicamos su velocidad cada fotograma para evitar que se detenga.
    float ballDeltaTime = powerUp.getBallDeltaTime(deltaTime);
    powerUp.update(deltaTime);
    multiBall.update(powerUp);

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

void MainGameState::moveBall(Body& movingBall, float deltaTime)
{
    Vector2& ballPos = movingBall.getPosition();
    Vector2& ballVel = movingBall.getVelocity();
    float ballRadius = movingBall.getRadius();

    this->physics.Gravity(ballVel.y, deltaTime);
    this->physics.ApplyFriction(ballVel.x, BALL_FRICTION, deltaTime);
    this->physics.Integrate(movingBall, deltaTime);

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

    // 6. Rebote en Largueros (con nuestras fisicas: rebota bien por arriba, por abajo y por el lado)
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
}

bool MainGameState::checkGoal(const Body& scoringBall)
{
    // 7. Detección de Gol
    if (CheckCollisionPointRec(scoringBall.getPosition(), goalP1.netArea)) {
        this->rules.addGoal(2);
        this->goalBannerTimer = 1.5f;
        this->goalBannerText = "¡GOL DEL JUGADOR 2!";
        this->goalBannerColor = BLUE;
        std::cout << "¡GOL DEL JUGADOR 2! Marcador: " << rules.getScoreP1() << " - " << rules.getScoreP2() << std::endl;
        return true;
    }

    if (CheckCollisionPointRec(scoringBall.getPosition(), goalP2.netArea)) {
        this->rules.addGoal(1);
        this->goalBannerTimer = 1.5f;
        this->goalBannerText = "¡GOL DEL JUGADOR 1!";
        this->goalBannerColor = RED;
        std::cout << "¡GOL DEL JUGADOR 1! Marcador: " << rules.getScoreP1() << " - " << rules.getScoreP2() << std::endl;
        return true;
    }

    return false;
}

void MainGameState::hitBallWithPlayers(Body& targetBall)
{
    // 8. Colisiones Pelota - Jugadores (pasos del png: normal, velocidad relativa, rebote con e)
    collideBallWith(targetBall, this->player1.body, E_PLAYER);
    collideBallWith(targetBall, this->player2.body, E_PLAYER);

    // 9. Impacto de las patadas con la pelota.
    kickBall(player1, targetBall);
    kickBall(player2, targetBall);
}

void MainGameState::render()
{
    BeginDrawing();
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
        DrawCircleV(ballPos, r, DARKPURPLE);
        DrawCircleLinesV(ballPos, r, VIOLET);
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
        DrawCircleV(ballPos, r, BLACK);
    }
    if (multiBall.isActive())
    {
        // El borde naranja la distingue de la pelota original
        const Body& extraBall = multiBall.getBall();
        DrawCircleV(extraBall.getPosition(), extraBall.getRadius(), ORANGE);
        DrawCircleV(extraBall.getPosition(), extraBall.getRadius() - 4.0f, BLACK);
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

    // Marcador (HUD)
    std::string scoreText = std::to_string(rules.getScoreP1()) + "  -  " + std::to_string(rules.getScoreP2());
    const float scoreFontSize = 40.0f;
    const float textSpacing = 1.0f;
    Vector2 scoreSize = MeasureTextEx(hudFont, scoreText.c_str(), scoreFontSize, textSpacing);
    DrawTextEx(hudFont, scoreText.c_str(),
               {540.0f - (scoreSize.x / 2.0f), 25.0f},
               scoreFontSize, textSpacing, darkSky ? WHITE : BLACK); // Blanco si el cielo es oscuro

    int minutes = (int)rules.getTimeLeft() / 60;
    int seconds = (int)rules.getTimeLeft() % 60;
    char timerBuffer[16];
    snprintf(timerBuffer, sizeof(timerBuffer), "%02d:%02d", minutes, seconds);

    Color timerColor = (rules.getTimeLeft() <= 10.0f) ? RED : (darkSky ? LIGHTGRAY : DARKGRAY); // Se pone rojo en los últimos 10 segundos
    const float timerFontSize = 30.0f;
    Vector2 timerSize = MeasureTextEx(hudFont, timerBuffer, timerFontSize, textSpacing);
    DrawTextEx(hudFont, timerBuffer,
               {540.0f - (timerSize.x / 2.0f), 65.0f},
               timerFontSize, textSpacing, timerColor);

    if (debugEnabled)
    {
        renderDebug();
    }

    // Cartel temporal de ¡GOL!
    if (this->goalBannerTimer > 0.0f)
    {
        int bannerFontSize = 45;
        int bannerTextWidth = MeasureText(this->goalBannerText.c_str(), bannerFontSize);
        int bannerX = 540 - (bannerTextWidth / 2);
        int bannerY = 270;

        // Recuadro semitransparente con borde del color del goleador
        DrawRectangle(bannerX - 40, bannerY - 15, bannerTextWidth + 80, 75, Fade(BLACK, 0.75f));
        DrawRectangleLines(bannerX - 40, bannerY - 15, bannerTextWidth + 80, 75, this->goalBannerColor);

        // Texto del gol
        DrawText(this->goalBannerText.c_str(), bannerX, bannerY, bannerFontSize, this->goalBannerColor);
    }

    if (paused)
    {
        renderPauseMenu();
    }

    EndDrawing();
}

// Menú de pausa encima del partido congelado
void MainGameState::renderPauseMenu()
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.6f));

    const Rectangle panel = { 540.0f - 280.0f, 170.0f, 560.0f, 380.0f };
    DrawRectangleRounded(panel, 0.08f, 12, { 14, 23, 43, 240 });
    DrawRectangleRoundedLinesEx(panel, 0.08f, 12, 3.0f, Fade(WHITE, 0.25f));

    const float titleSize = 46.0f;
    const Vector2 titleMeasure = MeasureTextEx(hudFont, "PAUSA", titleSize, 2.0f);
    DrawTextEx(hudFont, "PAUSA", { 540.0f - titleMeasure.x / 2.0f, 200.0f }, titleSize, 2.0f, WHITE);

    const char* hint = "Quien abandona pierde el partido";
    DrawText(hint, 540 - MeasureText(hint, 18) / 2, 258, 18, Fade(WHITE, 0.7f));

    const Color optionColors[PAUSE_OPTION_COUNT] = { { 92, 220, 126, 255 }, RED, BLUE };
    for (int option = 0; option < PAUSE_OPTION_COUNT; ++option)
    {
        const Rectangle bounds = pauseOptionBounds(option);
        const bool selected = option == pauseSelection;

        DrawRectangleRounded(bounds, 0.3f, 10,
                             selected ? optionColors[option] : Fade(optionColors[option], 0.25f));
        if (selected)
        {
            DrawRectangleRoundedLinesEx(bounds, 0.3f, 10, 3.0f, WHITE);
        }

        const int fontSize = 22;
        DrawText(PAUSE_LABELS[option],
                 540 - MeasureText(PAUSE_LABELS[option], fontSize) / 2,
                 static_cast<int>(bounds.y + (bounds.height - fontSize) / 2.0f),
                 fontSize, selected ? WHITE : Fade(WHITE, 0.75f));
    }

    const char* controls = "ESC: CONTINUAR    FLECHAS / W-S: ELEGIR    ENTER: ACEPTAR";
    DrawText(controls, 540 - MeasureText(controls, 16) / 2, 520, 16, Fade(WHITE, 0.6f));
}

void MainGameState::renderPlayer(const Player& player)
{
    Rectangle source = {0.0f, 0.0f, (float)player.texture.width, (float)player.texture.height};

    // El destino sigue siendo el cuerpo fisico: el dibujo no cambia las colisiones.
    DrawTexturePro(player.texture, source, player.body.getRect(),
                   {0.0f, 0.0f}, 0.0f, WHITE);
}

// Fondo y césped del estadio elegido. Si el estadio no tiene sprites
// (Cancha clásica) se mantiene el dibujo original: fondo claro y suelo verde liso.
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
                       {0.0f, GROUND_Y, FIELD_WIDTH, (float)GetScreenHeight() - GROUND_Y},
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
    }
}

void MainGameState::renderPowerUp()
{
    const Color hudPowerColor = darkSky ? GOLD : DARKPURPLE;

    if (powerUp.isAvailable())
    {
        Vector2 position = powerUp.getPosition();
        const PowerUpInfo& info = PowerUp::getInfo(powerUp.getType());
        DrawCircleV(position, powerUp.getRadius() + 4.0f, Fade(info.color, 0.28f));
        DrawCircleV(position, powerUp.getRadius(), info.color);
        DrawCircleLinesV(position, powerUp.getRadius(), DARKPURPLE);
        renderPowerUpIcon(info.type, position);

        const char* message = TextFormat("Salta para recoger: %s", info.name);
        DrawText(message, 540 - MeasureText(message, 18) / 2, 105, 18, hudPowerColor);
    }

    if (powerUp.getRemainingTime() > 0.0f)
    {
        const char* message = TextFormat("%s: %.1f s",
            PowerUp::getInfo(powerUp.getActiveType()).name, powerUp.getRemainingTime());
        DrawText(message, 540 - MeasureText(message, 20) / 2, 105, 20, hudPowerColor);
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
