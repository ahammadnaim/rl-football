#include "League.hpp"

League::League() {}
League::League(string lName) : name(lName) {}
League::~League()
{
    for (Match *m : matches)
        delete m;
}
string League::getName() const { return name; }
void League::addClub(Club *club) { clubs.push_back(club); }
void League::addMatch(Match *match) { matches.push_back(match); }
void League::addPlayer(Player *player)
{
    allPlayers.push_back(player);
    switch (player->getPosition())
    {
    case GK:
        gks.push_back(player);
        break;
    case DEF:
        defs.push_back(player);
        break;
    case MID:
        mids.push_back(player);
        break;
    case FW:
        fws.push_back(player);
        break;
    }
}