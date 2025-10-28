#pragma once
#include "Physics.h"
#include "controller.h"
#include "raymath.h"


class Game {
private:
    Camera3D cam{};
    PhysicsWorld world;

    RigidBody ball;
    Team enemyTeam = Team(RED, world, &ball, true);
    Team myTeam = Team(BLUE, world, &ball);
    float matchTimeLeft = 1.0f;
    float matchDuration = 10.0f; 

public:
    bool matchended = false;
    int scorePlayer = 0;
    int scoreEnemy = 0;
    Game();
    void ResetBall();
    void HandleInput();
    void CheckGoals();
    void Update(float dt);
    void DrawGoal(const Vector3& center, Color color) const;
    void Draw() const;
    void ResetMatch();
};
