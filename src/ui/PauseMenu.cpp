#include "PauseMenu.hpp"

#include "I18n.hpp"
#include "Screen.hpp"
#include "SoundManager.hpp"
#include "Theme.hpp"

namespace
{
    const char* const LABELS[PauseMenu::OPTION_COUNT] = {
        N_("CONTINUAR"),
        N_("ABANDONA EL JUGADOR 1"),
        N_("ABANDONA EL JUGADOR 2")
    };

    Rectangle optionBounds(int option)
    {
        const float width = 440.0f;
        return { Theme::CENTER_X - width / 2.0f, 300.0f + option * 66.0f, width, 52.0f };
    }
}

void PauseMenu::open()
{
    setOpened(true);
    selection = CONTINUE;
}

void PauseMenu::close()
{
    setOpened(false);
}

void PauseMenu::setOpened(bool value)
{
    opened = value;
    SoundManager::instance().setCrowdPaused(value);
    SoundManager::instance().play(SoundId::MenuSelect);
}

PauseMenu::Option PauseMenu::handleInput()
{
    const int previousSelection = selection;

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
    {
        selection = (selection + OPTION_COUNT - 1) % OPTION_COUNT;
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
    {
        selection = (selection + 1) % OPTION_COUNT;
    }

    const Vector2 mouse = Screen::mousePosition();
    const Vector2 mouseDelta = GetMouseDelta();
    for (int option = 0; option < OPTION_COUNT; ++option)
    {
        if (!CheckCollisionPointRec(mouse, optionBounds(option)))
        {
            continue;
        }
        // Solo seguimos al ratón si se mueve, para no pisar la elección con teclado
        if (mouseDelta.x != 0.0f || mouseDelta.y != 0.0f)
        {
            selection = option;
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            return static_cast<Option>(option);
        }
    }

    if (selection != previousSelection)
    {
        SoundManager::instance().play(SoundId::MenuMove);
    }

    const bool accepted = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE);
    return accepted ? static_cast<Option>(selection) : NONE;
}

// Encima del partido congelado
void PauseMenu::render(Color accent) const
{
    Theme::dimScreen(0.72f);
    Theme::panel({ Theme::CENTER_X - 280.0f, 170.0f, 560.0f, 390.0f });
    Theme::textCentered(_("PAUSA"), Theme::CENTER_X, 184.0f, 70.0f, Theme::TEXT);
    Theme::textCentered(_("Quien abandona pierde el partido"), Theme::CENTER_X, 254.0f, 28.0f, Theme::TEXT_MUTED);

    const Color colors[OPTION_COUNT] = { accent, Theme::PLAYER_1, Theme::PLAYER_2 };
    for (int option = 0; option < OPTION_COUNT; ++option)
    {
        Theme::button(optionBounds(option), _(LABELS[option]), colors[option], option == selection);
    }

    Theme::textCentered(_("ESC: CONTINUAR    FLECHAS / W-S: ELEGIR    ENTER: ACEPTAR"),
                        Theme::CENTER_X, 514.0f, 24.0f, Theme::TEXT_MUTED);
}
