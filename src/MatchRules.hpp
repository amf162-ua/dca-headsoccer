#pragma once

// Reglas del partido: marcador, tiempo y ganador. No dibuja ni depende de raylib,
// así que se puede probar sin abrir una ventana.
class MatchRules
{
    public:
        static constexpr float MATCH_DURATION = 90.0f; // Segundos que dura un partido

        void reset();
        void addGoal(int playerNumber);  // Suma un gol al jugador 1 o 2
        bool update(float deltaTime);    // Descuenta tiempo. Devuelve true si el partido ha terminado

        int getScoreP1() const;
        int getScoreP2() const;
        float getTimeLeft() const;

        static int winnerFor(int score1, int score2); // 1 o 2 = ganador; 0 = empate

    private:
        int scoreP1 = 0;
        int scoreP2 = 0;
        float timeLeft = MATCH_DURATION;
};
