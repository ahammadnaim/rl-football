#pragma once
#include "util.hpp"
#include "player.hpp"

class Club
{
public:
    string name;
    vector<Player *> squad;
    int matchesPlayed = 0;
    int wins = 0;
    int draws = 0;
    int losses = 0;
    int goalsFor = 0;
    int goalsAgainst = 0;
    int goalDifference = 0;
    int points = 0;

    Club();
    Club(string cName);

    string getName();
    void addPlayer(Player *player);
    void updateClubStats(int scored, int conceded, int clubMatchesPlayed); // Modified to pass matches
};