#pragma once

#include <GameState.hpp>
#include <entt/entt.hpp>

#include "MatchRules.hpp"
#include "Stadium.hpp"
#include "systems/DebugSystem.hpp"
#include "ui/PauseMenu.hpp"
#include "ui/StadiumView.hpp"

/*
    Un partido. Guarda el registro de entidades (ecs/) y decide en qué orden se
    ejecutan los sistemas (systems/) y qué se dibuja (ui/).
*/
class MainGameState : public GameState
{
    public:
        explicit MainGameState(StadiumId stadium = StadiumId::Classic);

        void init() override;
        void handleInput() override;
        void update(float deltaTime) override;
        void render() override;

        void pause() override {}
        void resume() override {}

    private:
        void handlePauseInput();
        void updateGoalBanner(float deltaTime);
        void playCountdown();
        void simulate(float deltaTime);
        void scoreGoal(int scorer);
        void finishMatch(int forfeitWinner = 0); // 0 = se ha acabado el tiempo

        entt::registry registry;
        MatchRules rules; // Marcador y tiempo del partido
        StadiumId stadium;
        StadiumView stadiumView;
        PauseMenu pauseMenu;
        DebugSystem debug;

        float goalBannerTimer = 0.0f; // Mientras dura el cartel de gol, el partido está parado
        int lastScorer = 0;
        int lastTickSecond = 0;       // Último segundo avisado en la cuenta atrás final
        float lastDeltaTime = 1.0f / 60.0f;
};
