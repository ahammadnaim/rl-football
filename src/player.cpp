#include "player.hpp"
#include "club.hpp"

Player::Player() {}
Player::Player(string pName, Position pos, Club *cl) : name(pName), position(pos), club(cl)
{
    club->addPlayer(this);
}
Player::Player(string pName, Position pos, Club *cl, RigidBody *body) : name(pName), position(pos), club(cl), actor(body)
{
}
string Player::getName() { return name; }
Position Player::getPosition() { return position; }
string Player::getPositionString()
{
    switch (position)
    {
    case GK:
        return "GK";
    case DEF:
        return "DEF";
    case MID:
        return "MID";
    case FW:
        return "FW";
    default:
        return "";
    }
}
Club *Player::getClub() { return club; }
double Player::getRating() { return avgRating; }
void Player::updateRating(double rating, int matchesPlayed)
{
    if (matchesPlayed == 0)
        return;
    if (matchesPlayed == 1)
    { // First match
        avgRating = rating;
    }
    else
    {
        avgRating = ((avgRating * (matchesPlayed - 1)) + rating) / (double)matchesPlayed;
    }
}
