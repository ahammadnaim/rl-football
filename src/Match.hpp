#pragma once
#include "util.hpp"

class Match
{
public:
    Club *club1;
    Club *club2;
    int score1 = 0;
    int score2 = 0;

    Match();
    Match(Club *c1, Club *c2);

    // showMatchResult is removed, will be handled by GUI
    Club *getClub1();
    Club *getClub2();
    void updateScores(int s1, int s2);
};
