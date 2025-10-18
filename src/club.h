#pragma once
#include "player.h"

using namespace std;

class League;

class Club {
    string name;
    int matchesPlayed = 0, wins = 0, losses = 0, draws = 0,
        goalsFor = 0, goalsAgainst = 0, goalDifference = 0, points = 0;
        
public:
    vector<Player*> squad;
    Club();
    Club(string);

    string getName();
    void addPlayer(Player*);
    void updateClubStats(int, int);

    friend void showStandings(League&);
    friend bool compareClubs(Club*, Club*);
};