#pragma once
#include "raylib.h"
#include "raymath.h"
#include "Physics.h"
#include "util.hpp"
#include "player.hpp"
#include <vector>
#include <string>
#include <map>

using namespace std;
// --- Global constants ---
extern Vector3 goalLeftCenter;
extern Vector3 goalRightCenter;
extern float goalWidth;
extern float goalHeight;
extern const float fieldHalfWidth;
extern const float fieldHalfLength;
extern const Color wallColor;

// --- Base Controller ---
class Controller
{
public:
    virtual void Update(Player *player, float dt) = 0;
    virtual ~Controller() {}
};

// --- Player Controller ---
class PlayerController : public Controller
{
public:
    void Update(Player *player, float dt) override;
};

// --- AI Controller ---
class AIController : public Controller
{
public:
    RigidBody *ball;
    Player *teamPlayers[11];

    AIController(RigidBody *b, Player *players[11]);

    void Update(Player *player, float dt) override;
    float formationSpacing = 8.0f;      // spacing multiplier for formation offsets
    float passSpeed = 12.0f;           // speed when passing the ball
    float dribbleSpeed = 3.5f;         // when carrying ball (slow)
    float interceptRange = 6.0f;       // distance to attempt interception
    float pressRange = 10.0f;          // range to start press behavior
    float supportRange = 12.0f;        //
private:
    float randf(float a, float b);
    float length(const Vector3 &v);
    Vector3 normalize(const Vector3 &v);
    float dist(const Vector3 &a, const Vector3 &b);

    std::vector<Player*> getTeammates(Player *self);
    Vector3 roleOffset(Position pos, bool attacking);
    float opennessScore(Player *self, Player *candidate);
    Player *choosePassTarget(Player *self, std::vector<Player*> mates);
};

// --- Team Definition ---
void UpdateThirdPersonCamera(Camera3D& camera, const Player* targetPlayer);

class Team
{
public:
    Player *players[11];
    Controller *activeController = nullptr;
    int selectedIndex = 0;
    Color teamColor;
    bool isAI = false;

    Team(Color c, PhysicsWorld &world, RigidBody *ball, bool _isAI = false, float zPos = 0.0f);
    ~Team();

    void ResetPositions(float zPos);
    void SelectPlayerByMouse(const Camera3D &cam);
    void Update(float dt, Camera3D &cam);
    const Player* GetSelectedPlayer() const;
    void DrawSelection(const Camera3D &cam) const;

private:
    AIController *aiControllers[11] = {nullptr};
};