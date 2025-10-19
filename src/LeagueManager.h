#ifndef LEAGUEMANAGER_H
#define LEAGUEMANAGER_H

#include "match.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <random>
#include <algorithm>
#include <fstream>

using namespace std;

extern vector<League> leagues;
extern vector<Club> clubs;
extern vector<Player> players;
extern random_device rd;
extern mt19937 gen;
extern uniform_real_distribution<> randomRating;
extern uniform_int_distribution<> randomScore;

class League {
    string name;
    int nextMatchIndex = 0;
    vector<Club*> clubs;
    vector<Match*> matches;
    vector<Player*> allPlayers, gks, defs, mids, fws;

public:
    League();
    League(string);
    ~League();

    string getName() const;
    void addClub(Club*);
    void addMatch(Match*);
    void addPlayer(Player*);
    void update();
    void draw();

    friend void generateFixture(League&);
    friend void enterMatch(League&);
    friend void completeSeason(League&);
    friend void showMatchHistory(League&);
    friend void showStandings(League&);
    friend void showTopPlayers(League&);
};

void generateFixture(League&);
void enterMatch(League&, bool);
void completeSeason(League&);
void showMatchHistory(League&);

bool compareClubs(Club*, Club*);
void showStandings(League&);
void showTopPlayers(League&);

int createLeague();
void registerClubs(int, ifstream&);
void registerClubs(int, ifstream&, istream&);

void readInt (int&);
int countNames (ifstream&);
void showHeader(string);
void showFooter();
void loadplayerNames(ifstream&);

#endif