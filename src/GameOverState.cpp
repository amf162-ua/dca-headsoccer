#include <GameOverState.hpp>
#include <MainGameState.hpp>
#include <MenuState.hpp>
#include <StateMachine.hpp>
#include <MatchRules.hpp>
#include <ResourcesManager.hpp>
#include <Screen.hpp>
#include <SoundManager.hpp>
#include <Theme.hpp>
#include <I18n.hpp>

namespace
{
    constexpr int OPTION_REMATCH = 0;
    constexpr int OPTION_MENU = 1;
    constexpr int OPTION_COUNT = 2;

    Rectangle optionBounds(int option)
    {
        return {290.0f + option * 260.0f, 460.0f, 240.0f, 64.0f};
    }
}

// Evaluamos el resultado del partido directamente en el constructor
GameOverState::GameOverState(int score1, int score2, StadiumId stadium, int forfeitWinner)
    : finalScoreP1(score1), finalScoreP2(score2), stadium(stadium),
      winner(0), forfeit(forfeitWinner == 1 || forfeitWinner == 2)
{
    // Si alguien abandona gana el otro, vaya como vaya el marcador
    winner = forfeit ? forfeitWinner : MatchRules::winnerFor(finalScoreP1, finalScoreP2);

    if (winner == 1)
    {
        winnerMessage = _("¡GANA EL JUGADOR 1!");
    }
    else if (winner == 2)
    {
        winnerMessage = _("¡GANA EL JUGADOR 2!");
    }
    else
    {
        winnerMessage = _("¡EMPATE!");
    }
}

void GameOverState::init()
{
    SoundManager::instance().stopCrowd();
    SoundManager::instance().play(SoundId::FinalWhistle);
}

void GameOverState::handleInput()
{
    const int previousOption = selectedOption;

    // Atajos: R -> Revancha, M -> Menú principal
    if (IsKeyPressed(KEY_R))
    {
        chooseOption(OPTION_REMATCH);
        return;
    }
    if (IsKeyPressed(KEY_M))
    {
        chooseOption(OPTION_MENU);
        return;
    }

    // Botones con teclado. Sin Espacio: es la patada y podría pulsarse sin querer al acabar.
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
    {
        selectedOption = OPTION_REMATCH;
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
    {
        selectedOption = OPTION_MENU;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))
    {
        chooseOption(selectedOption);
        return;
    }

    // Botones con ratón
    const Vector2 mouse = Screen::mousePosition();
    for (int option = 0; option < OPTION_COUNT; ++option)
    {
        if (!CheckCollisionPointRec(mouse, optionBounds(option)))
        {
            continue;
        }
        if (GetMouseDelta().x != 0.0f || GetMouseDelta().y != 0.0f)
        {
            selectedOption = option;
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            chooseOption(option);
            return;
        }
    }

    if (selectedOption != previousOption)
    {
        SoundManager::instance().play(SoundId::MenuMove);
    }
}

void GameOverState::chooseOption(int option)
{
    SoundManager::instance().play(SoundId::MenuSelect);
    if (option == OPTION_REMATCH)
    {
        // Revancha en el mismo estadio
        this->state_machine->add_state(std::make_unique<MainGameState>(stadium), true);
    }
    else
    {
        this->state_machine->add_state(std::make_unique<MenuState>(), true);
    }
}

void GameOverState::update(float deltaTime)
{
}

void GameOverState::render()
{
    const StadiumInfo &stadiumInfo = Stadiums::get(stadium);
    ResourcesManager &resources = ResourcesManager::instance();

    Screen::begin();
    ClearBackground(Theme::PANEL_SOFT);

    // El estadio del partido, oscurecido detrás del panel
    if (stadiumInfo.backgroundSprite != nullptr)
    {
        DrawTexture(resources.getTexture(stadiumInfo.backgroundSprite), 0, 0, WHITE);
    }
    if (stadiumInfo.standSprite != nullptr)
    {
        DrawTexture(resources.getTexture(stadiumInfo.standSprite), 0, 0, WHITE);
    }
    if (stadiumInfo.grassSprite != nullptr)
    {
        DrawTexture(resources.getTexture(stadiumInfo.grassSprite), 0, 600, WHITE);
    }
    Theme::dimScreen(0.72f);

    Theme::panel({260.0f, 130.0f, 560.0f, 440.0f});
    Theme::textCentered(forfeit ? _("VICTORIA POR ABANDONO") : _("FIN DEL PARTIDO"),
                        Theme::CENTER_X, 154.0f, 40.0f, Theme::TEXT_MUTED);

    // Franja con el color del ganador
    const Color winnerColor = (winner == 1)   ? Theme::PLAYER_1
                              : (winner == 2) ? Theme::PLAYER_2
                                              : Theme::EDGE;
    DrawRectangle(276, 204, 528, 64, winnerColor);
    Theme::textCentered(winnerMessage, Theme::CENTER_X, 206.0f, 58.0f, WHITE);

    // Resultado
    DrawTexture(resources.getPlayerTexture(1), 300, 312, WHITE);
    DrawTexture(resources.getPlayerTexture(2), 730, 312, WHITE);
    Theme::textCentered(std::to_string(finalScoreP1), 420.0f, 278.0f, 140.0f, Theme::TEXT);
    Theme::textCentered("-", Theme::CENTER_X, 278.0f, 140.0f, Theme::TEXT_MUTED);
    Theme::textCentered(std::to_string(finalScoreP2), 660.0f, 278.0f, 140.0f, Theme::TEXT);
    Theme::textCentered(_(stadiumInfo.name), Theme::CENTER_X, 410.0f, 32.0f, stadiumInfo.accent);

    const char *const optionLabels[OPTION_COUNT] = {_("REVANCHA"), _("MENÚ")};
    for (int option = 0; option < OPTION_COUNT; ++option)
    {
        Theme::button(optionBounds(option), optionLabels[option],
                      stadiumInfo.accent, option == selectedOption);
    }
    Theme::textCentered(_("R: REVANCHA      M: MENÚ"), Theme::CENTER_X, 530.0f, 26.0f, Theme::TEXT_MUTED);
    Screen::end();
}
