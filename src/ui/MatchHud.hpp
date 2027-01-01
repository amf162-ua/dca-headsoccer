#pragma once

extern "C" {
    #include <raylib.h>
}

class MatchRules;
class PowerUp;

// Marcador, reloj, aviso del power-up y cartel de gol.
namespace MatchHud
{
    void render(const MatchRules& rules, const PowerUp& powerUp, Color accent);
    void renderGoalBanner(int scorer);
}
