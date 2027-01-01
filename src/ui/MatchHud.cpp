#include "MatchHud.hpp"

#include <string>

#include "I18n.hpp"
#include "MatchRules.hpp"
#include "PowerUp.hpp"
#include "Theme.hpp"

namespace
{
    // El efecto en marcha o, si no hay, el objeto que se puede recoger
    void renderPowerUpNotice(const PowerUp& powerUp)
    {
        std::string notice;
        Color color = Theme::EDGE;
        if (powerUp.getRemainingTime() > 0.0f)
        {
            const PowerUpInfo& info = PowerUp::getInfo(powerUp.getActiveType());
            notice = TextFormat("%s  %.1f s", _(info.name), powerUp.getRemainingTime());
            color = info.color;
        }
        else if (powerUp.isAvailable())
        {
            const PowerUpInfo& info = PowerUp::getInfo(powerUp.getType());
            notice = TextFormat(_("Salta para recoger: %s"), _(info.name));
            color = info.color;
        }
        if (notice.empty())
        {
            return;
        }

        const float size = 28.0f;
        const float width = Theme::textWidth(notice, size) + 48.0f;
        Theme::panel({ Theme::CENTER_X - width / 2.0f, 106.0f, width, 38.0f }, color);
        Theme::textCentered(notice, Theme::CENTER_X, 111.0f, size, Theme::TEXT);
    }
}

namespace MatchHud
{
    // El panel lleva su propio fondo, así que se lee igual en todos los estadios
    void render(const MatchRules& rules, const PowerUp& powerUp, Color accent)
    {
        Theme::panel({ 320.0f, 18.0f, 440.0f, 78.0f });
        DrawRectangle(332, 30, 64, 54, Theme::PLAYER_1);
        DrawRectangle(684, 30, 64, 54, Theme::PLAYER_2);
        Theme::textCentered(_("J1"), 364.0f, 33.0f, 46.0f, WHITE);
        Theme::textCentered(_("J2"), 716.0f, 33.0f, 46.0f, WHITE);
        Theme::textCentered(std::to_string(rules.getScoreP1()), 434.0f, 22.0f, 72.0f, Theme::TEXT);
        Theme::textCentered(std::to_string(rules.getScoreP2()), 646.0f, 22.0f, 72.0f, Theme::TEXT);

        const int timeLeft = (int)rules.getTimeLeft();
        const Color timerColor = (rules.getTimeLeft() <= 10.0f) ? RED : accent; // Rojo en los últimos 10 segundos
        Theme::textCentered(TextFormat("%02d:%02d", timeLeft / 60, timeLeft % 60),
                            Theme::CENTER_X, 32.0f, 50.0f, timerColor);

        renderPowerUpNotice(powerUp);
    }

    // Con el color del goleador
    void renderGoalBanner(int scorer)
    {
        const std::string message = (scorer == 1) ? _("¡GOL DEL JUGADOR 1!") : _("¡GOL DEL JUGADOR 2!");
        const Color color = (scorer == 1) ? Theme::PLAYER_1 : Theme::PLAYER_2;
        const float size = 68.0f;
        const float width = Theme::textWidth(message, size) + 80.0f;
        Theme::panel({ Theme::CENTER_X - width / 2.0f, 250.0f, width, 100.0f }, WHITE, color);
        Theme::textCentered(message, Theme::CENTER_X, 266.0f, size, WHITE);
    }
}
