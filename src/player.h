#pragma once
#include "mini_physics.h"
#include<string>

using namespace std;

class Club;

enum Position {
    GK, DEF, MID, FW
};

class Player {
    string name;
    Position position = GK;
    Club* club = nullptr;
    double avgRating = 0;

public:
    RigidBody* actor;
    Player();
    Player(string);
    Player(string, Position, Club*);
    ~Player();

    string getName();
    Position getPosition();
    string getPositionString();
    Club* getClub();
    double getRating();
    void updateRating(double, int);
};