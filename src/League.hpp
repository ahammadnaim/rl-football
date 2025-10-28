#pragma once
#include "Match.hpp"
#include "player.hpp"
#include "club.hpp"
#include "util.hpp"

class League
{
public:
    string name;
    vector<Club *> clubs;
    vector<Match *> matches;
    vector<Player *> allPlayers;
    vector<Player *> gks;
    vector<Player *> defs;
    vector<Player *> mids;
    vector<Player *> fws;
    int nextMatchIndex = 0;

    League();
    League(string lName);
    ~League();

    string getName() const;
    void addClub(Club *club);
    void addMatch(Match *match);
    void addPlayer(Player *player);
};


inline vector<League> leagues;
inline vector<Club> clubs;
inline vector<Player> players;
inline ifstream globalPlayerFile;
