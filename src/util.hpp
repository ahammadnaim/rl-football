#pragma once
#include "raylib.h"
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iomanip>
#include <random>
#include <limits>


using namespace std;

class Club;
class Player;

enum Position
{
    GK,
    DEF,
    MID,
    FW
};

inline random_device rd;
inline mt19937 gen(rd());
inline uniform_real_distribution<> randomRating(5.0, 9.5);
inline uniform_int_distribution<> randomScore(0, 4);