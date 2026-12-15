#include "MatchRules.hpp"

void MatchRules::reset()
{
    scoreP1 = 0;
    scoreP2 = 0;
    timeLeft = MATCH_DURATION;
}

void MatchRules::addGoal(int playerNumber)
{
    if (playerNumber == 1)
    {
        scoreP1++;
    }
    else if (playerNumber == 2)
    {
        scoreP2++;
    }
}

bool MatchRules::update(float deltaTime)
{
    timeLeft -= deltaTime;
    if (timeLeft < 0.0f)
    {
        timeLeft = 0.0f;
    }
    return timeLeft == 0.0f;
}

int MatchRules::getScoreP1() const
{
    return scoreP1;
}

int MatchRules::getScoreP2() const
{
    return scoreP2;
}

float MatchRules::getTimeLeft() const
{
    return timeLeft;
}

int MatchRules::winnerFor(int score1, int score2)
{
    if (score1 > score2)
    {
        return 1;
    }
    if (score2 > score1)
    {
        return 2;
    }
    return 0;
}
