#include <MainGameState.hpp>
#include <GameOverState.hpp>
#include <StateMachine.hpp>
#include <cmath>
#include <iostream>

#include "GameConfig.hpp"
#include "PowerUp.hpp"
#include "Screen.hpp"
#include "SoundManager.hpp"
#include "ecs/MatchEntities.hpp"
#include "systems/AnimationSystem.hpp"
#include "systems/BallSystem.hpp"
#include "systems/PlayerSystem.hpp"
#include "systems/QuakeSystem.hpp"
#include "systems/RenderSystem.hpp"
#include "ui/MatchHud.hpp"

MainGameState::MainGameState(StadiumId stadium)
    : stadium(stadium)
{
}

void MainGameState::init()
{
    const StadiumInfo& info = Stadiums::get(stadium);
    stadiumView.init(info);
    MatchEntities::create(registry, info.icyGround, info.quakes,
                          { info.gravityScale, info.jumpScale });
    MatchEntities::loadSprites(registry);

    rules.reset();
    lastTickSecond = GameConfig::COUNTDOWN_SECONDS + 1;
    SoundManager::instance().startCrowd();
    SoundManager::instance().play(SoundId::Whistle);
}

void MainGameState::handleInput()
{
    // Esc abre y cierra el menú de pausa
    if (IsKeyPressed(KEY_ESCAPE))
    {
        pauseMenu.isOpen() ? pauseMenu.close() : pauseMenu.open();
        return;
    }
    if (pauseMenu.isOpen())
    {
        handlePauseInput();
        return; // Con el juego en pausa los jugadores no se mueven
    }

    debug.handleInput();

    // Mientras se celebra un gol, los jugadores no responden
    if (goalBannerTimer > 0.0f)
    {
        PlayerSystem::stop(registry);
        return;
    }
    PlayerSystem::readKeyboard(registry);
    PlayerSystem::applyIntents(registry, GetFrameTime()); // handleInput no recibe el delta time
}

void MainGameState::handlePauseInput()
{
    switch (pauseMenu.handleInput())
    {
        case PauseMenu::CONTINUE:   pauseMenu.close(); break;
        case PauseMenu::FORFEIT_P1: finishMatch(2); break; // Quien abandona pierde
        case PauseMenu::FORFEIT_P2: finishMatch(1); break;
        default: break;
    }
}

void MainGameState::finishMatch(int forfeitWinner)
{
    state_machine->add_state(
        std::make_unique<GameOverState>(rules.getScoreP1(), rules.getScoreP2(), stadium, forfeitWinner), true);
}

void MainGameState::update(float deltaTime)
{
    // En pausa se congela todo: reloj, físicas y cartel de gol
    if (pauseMenu.isOpen())
    {
        return;
    }
    lastDeltaTime = deltaTime;

    // El público se anima siempre, también durante el cartel de gol (lo celebra)
    const bool celebrating = goalBannerTimer > 0.0f;
    stadiumView.update(deltaTime, celebrating);
    QuakeSystem::update(registry, deltaTime);
    AnimationSystem::update(registry, deltaTime);
    if (celebrating)
    {
        updateGoalBanner(deltaTime);
        return;
    }

    if (rules.update(deltaTime))
    {
        finishMatch();
        return;
    }
    playCountdown();
    simulate(deltaTime);
}

void MainGameState::updateGoalBanner(float deltaTime)
{
    goalBannerTimer -= deltaTime;
    if (goalBannerTimer <= 0.0f)
    {
        goalBannerTimer = 0.0f;
        MatchEntities::resetPositions(registry);
        SoundManager::instance().play(SoundId::Whistle);
    }
}

// Un aviso por cada uno de los últimos segundos
void MainGameState::playCountdown()
{
    const int secondsLeft = static_cast<int>(std::ceil(rules.getTimeLeft()));
    if (secondsLeft < lastTickSecond)
    {
        lastTickSecond = secondsLeft;
        SoundManager::instance().play(SoundId::Tick);
    }
}

// Un paso del partido. El orden de los sistemas importa.
void MainGameState::simulate(float deltaTime)
{
    PowerUp& powerUp = registry.ctx().get<PowerUp>();

    PlayerSystem::move(registry, deltaTime);
    if (PlayerSystem::collectPowerUp(registry))
    {
        const bool freeze = powerUp.getActiveType() == PowerUpType::FreezeOpponent;
        SoundManager::instance().play(freeze ? SoundId::Freeze : SoundId::PowerUp);
    }

    // La pelota lenta usa su propio deltaTime: así también se ralentizan sus rebotes
    const float ballDeltaTime = powerUp.getBallDeltaTime(deltaTime);
    powerUp.update(deltaTime);
    BallSystem::syncExtraBall(registry);
    PlayerSystem::applyGiantHead(registry);

    BallSystem::move(registry, ballDeltaTime);
    QuakeSystem::shakeBalls(registry);
    if (const int scorer = BallSystem::findScorer(registry); scorer != 0)
    {
        scoreGoal(scorer);
        return;
    }
    BallSystem::hitWithPlayers(registry);
}

void MainGameState::scoreGoal(int scorer)
{
    rules.addGoal(scorer);
    lastScorer = scorer;
    goalBannerTimer = GameConfig::GOAL_BANNER_TIME;
    SoundManager::instance().play(SoundId::Goal);
    std::cout << "¡GOL DEL JUGADOR " << scorer << "! Marcador: "
              << rules.getScoreP1() << " - " << rules.getScoreP2() << std::endl;
}

void MainGameState::render()
{
    const Color accent = Stadiums::get(stadium).accent;

    Screen::begin();
    stadiumView.renderBackground();

    // Todo lo que está sobre el campo se mueve con él; el marcador se queda quieto
    const Quake& quake = registry.ctx().get<Quake>();
    Screen::pushOffset(QuakeSystem::offset(quake));
    stadiumView.renderField(QuakeSystem::intensity(quake));
    RenderSystem::render(registry);
    Screen::popOffset();

    stadiumView.renderForeground();
    MatchHud::render(rules, registry.ctx().get<PowerUp>(), accent);
    Screen::pushOffset(QuakeSystem::offset(quake));
    RenderSystem::renderBalls(registry, stadium == StadiumId::Lunar);
    debug.render(registry, lastDeltaTime);
    Screen::popOffset();

    if (goalBannerTimer > 0.0f)
    {
        MatchHud::renderGoalBanner(lastScorer);
    }
    if (pauseMenu.isOpen())
    {
        pauseMenu.render(accent);
    }
    Screen::end();
}
