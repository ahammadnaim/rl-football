#pragma once
#include "util.hpp"
#include "Physics.h"
class Club;
class Player
{
public:
    string name;
    Position position;
    Club *club;
    double avgRating = 0.0;
        RigidBody* actor = nullptr; 

    Player();
    Player(string pName, Position pos, Club *cl);
    Player(string pName, Position pos, Club *cl, RigidBody *body);

    string getName();
    Position getPosition();
    string getPositionString();
    Club *getClub();
    double getRating();
    void updateRating(double rating, int matchesPlayed);
};
