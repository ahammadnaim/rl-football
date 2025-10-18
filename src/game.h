#pragma once
#include "sky.h"
#include "mini_physics.h"
#include "team.h"
#include "menu.h"

class Game
{
private:
    Camera3D cam{};
    PhysicsWorld world;
    sky _sky;

    RigidBody ball;
    Team enemyTeam = Team(RED, &world, &ball, true);
    Team myTeam = Team(BLUE, &world, &ball);
    TeamSelectionMenu *teamSelection = nullptr;
    bool isSelectingTeams = true;

    // Goals
    Vector3 goalLeftCenter{0, 1.5f, -10};
    Vector3 goalRightCenter{0, 1.5f, 10};
    float goalWidth = 3.0f;
    float goalHeight = 2.5f;
    int scorePlayer = 0;
    int scoreEnemy = 0;

public:
    Game() : world(-9.8f, 0.6f, 0.94f),
             ball({0, 2, 0}, 0.3f, 0.43f, false, WHITE)
    {
        cam.position = {0, 8, 16};
        cam.target = {0, 0, 0};
        cam.up = {0, 1, 0};
        cam.fovy = 45;
        cam.projection = CAMERA_PERSPECTIVE;

        world.AddPlane({0, 1, 0}, 0.0f, GREEN);
        world.AddBody(&ball);
    }

    void ResetBall()
    {
        ball.pos = {0, 2, 0};
        ball.vel = {0, 0, 0};
    }

    void HandleInput()
    {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
            myTeam.SelectPlayerByMouse(cam);

        if (IsKeyPressed(KEY_SPACE))
            ball.vel = Vector3Add(ball.vel, {0, 3, -6});
    }

    void CheckGoals()
    {
        if (fabs(ball.pos.x - goalLeftCenter.x) < goalWidth &&
            ball.pos.y < goalHeight &&
            ball.pos.z < goalLeftCenter.z + 0.5f && ball.pos.z > goalLeftCenter.z - 0.5f)
        {
            scorePlayer++;
            ResetBall();
        }
        if (fabs(ball.pos.x - goalRightCenter.x) < goalWidth &&
            ball.pos.y < goalHeight &&
            ball.pos.z < goalRightCenter.z + 0.5f && ball.pos.z > goalRightCenter.z - 0.5f)
        {
            scoreEnemy++;
            ResetBall();
        }
    }

    void Update(float dt)
    {
        HandleInput();
            myTeam.Update(dt);
            enemyTeam.Update(dt);
        world.Step(dt);
        if (isSelectingTeams)
        {
            if (teamSelection == nullptr)
            {
                teamSelection = new TeamSelectionMenu(players); // your players vector
            }
            if (teamSelection->teamselectiondone)
            {
                // Teams have been selected, initialize game with selected players
                std::vector<Player *> team1Players = teamSelection->GetTeam1Players();
                std::vector<Player *> team2Players = teamSelection->GetTeam2Players();

                // Initialize your teams with selected players
                myTeam = Team(BLUE, &world, &ball, team1Players, false);
                enemyTeam = Team(RED, &world, &ball, team2Players, true);

                delete teamSelection;
                teamSelection = nullptr;
                isSelectingTeams = false;
            }
            return; // Skip regular game update while selecting
        }

        CheckGoals();
    }

    void DrawGoal(const Vector3 &center, Color color) const
    {
        Vector3 p1 = Vector3Add(center, {-goalWidth, 0, 0});
        Vector3 p2 = Vector3Add(center, {goalWidth, 0, 0});
        Vector3 p3 = Vector3Add(center, {-goalWidth, goalHeight, 0});
        Vector3 p4 = Vector3Add(center, {goalWidth, goalHeight, 0});
        DrawLine3D(p1, p2, color);
        DrawLine3D(p1, p3, color);
        DrawLine3D(p2, p4, color);
        DrawLine3D(p3, p4, color);
    }

    void Draw() const
    {
        BeginDrawing();
        ClearBackground(SKYBLUE);
        BeginMode3D(cam);
        _sky.draw();
        world.Draw();
        DrawGoal(goalLeftCenter, RED);
        DrawGoal(goalRightCenter, BLUE);
        myTeam.DrawSelection(cam);
        EndMode3D();
        teamSelection ? teamSelection->DrawSelectionMenu() : void();

        DrawText(TextFormat("Player: %d   Enemy: %d", scorePlayer, scoreEnemy),
                 20, 20, 20, BLACK);
        DrawText("WASD to move, SPACE to kick", 20, 50, 20, DARKGRAY);
        EndDrawing();
    }
};
