#pragma once
#include "club.h"

class Match {
    Club *club1 = nullptr, *club2 = nullptr;
    int score1 = 0, score2 = 0;

public:
    Match();
    Match(Club*, Club*);

    Club* getClub1();
    Club* getClub2();
    void updateScores(int, int);
    void showMatchResult();
};
