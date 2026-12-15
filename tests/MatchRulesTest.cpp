#include "MatchRules.hpp"
#include <cassert>
#include <iostream>

void testScore()
{
    MatchRules rules;
    assert(rules.getScoreP1() == 0 && rules.getScoreP2() == 0);

    rules.addGoal(1);
    rules.addGoal(2);
    rules.addGoal(2);
    assert(rules.getScoreP1() == 1);
    assert(rules.getScoreP2() == 2);

    // Un jugador que no existe no cambia el marcador.
    rules.addGoal(3);
    assert(rules.getScoreP1() == 1 && rules.getScoreP2() == 2);
}

void testEndsByTime()
{
    MatchRules rules;
    assert(rules.getTimeLeft() == 90.0f);
    assert(!rules.update(89.0f));
    assert(rules.getTimeLeft() == 1.0f);

    // Termina al agotarse el tiempo, y el reloj nunca baja de cero.
    assert(rules.update(5.0f));
    assert(rules.getTimeLeft() == 0.0f);
}

void testWinnerAndReset()
{
    assert(MatchRules::winnerFor(3, 1) == 1);
    assert(MatchRules::winnerFor(0, 2) == 2);
    assert(MatchRules::winnerFor(2, 2) == 0); // Empate

    // Una partida nueva empieza de cero.
    MatchRules rules;
    rules.addGoal(1);
    rules.update(30.0f);
    rules.reset();
    assert(rules.getScoreP1() == 0);
    assert(rules.getTimeLeft() == MatchRules::MATCH_DURATION);
}

int main()
{
    testScore();
    testEndsByTime();
    testWinnerAndReset();
    std::cout << "Pruebas de las reglas superadas." << std::endl;
    return 0;
}
