#pragma once
#include "sky.h"
#include "mini_physics.h"
#include "controller.h"

class Game {
private:
    Camera3D cam{};
    PhysicsWorld world;
    sky _sky;

    RigidBody ball;
    RigidBody player;
    RigidBody enemy;
    Team myTeam = Team(BLUE, world, &ball);



    // Goals
    Vector3 goalLeftCenter{0, 1.5f, -10};
    Vector3 goalRightCenter{0, 1.5f, 10};
    float goalWidth = 3.0f;
    float goalHeight = 2.5f;
    int scorePlayer = 0;
    int scoreEnemy = 0;

public:
    Game() : world(-9.8f, 0.6f, 0.94f),
             ball({0, 2, 0}, 0.3f, 0.43f, false, WHITE),
             player({0, 0.5f, 2}, 0.5f, 70.0f, false, BLUE),
             enemy({1, 0.5f, -2}, 0.5f, 70.0f, false, RED)
    {
        cam.position = {0, 8, 16};
        cam.target = {0, 0, 0};
        cam.up = {0, 1, 0};
        cam.fovy = 45;
        cam.projection = CAMERA_PERSPECTIVE;

        world.AddPlane({0, 1, 0}, 0.0f, GREEN);
        world.AddBody(&ball);
        world.AddBody(&player);
        world.AddBody(&enemy);
    }

    void ResetBall() {
        ball.pos = {0, 2, 0};
        ball.vel = {0, 0, 0};
    }

    void HandleInput() {
        Vector3 move = {0};
        if (IsKeyDown(KEY_W)) move.z -= 1;
        if (IsKeyDown(KEY_S)) move.z += 1;
        if (IsKeyDown(KEY_A)) move.x -= 1;
        if (IsKeyDown(KEY_D)) move.x += 1;
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) myTeam.SelectPlayerByMouse(cam);
        

        if (Vector3Length(move) > 0)
            player.vel = Vector3Scale(Vector3Normalize(move), 5.0f);

        if (IsKeyPressed(KEY_SPACE))
            ball.vel = Vector3Add(ball.vel, {0, 3, -6});
    }

    void CheckGoals() {
        if (fabs(ball.pos.x - goalLeftCenter.x) < goalWidth &&
            ball.pos.y < goalHeight &&
            ball.pos.z < goalLeftCenter.z + 0.5f && ball.pos.z > goalLeftCenter.z - 0.5f) {
            scorePlayer++;
            ResetBall();
        }
        if (fabs(ball.pos.x - goalRightCenter.x) < goalWidth &&
            ball.pos.y < goalHeight &&
            ball.pos.z < goalRightCenter.z + 0.5f && ball.pos.z > goalRightCenter.z - 0.5f) {
            scoreEnemy++;
            ResetBall();
        }
    }

    void Update(float dt) {
        HandleInput();
        world.Step(dt);
        myTeam.Update(dt);

        CheckGoals();
    }

    void DrawGoal(const Vector3& center, Color color) const {
        Vector3 p1 = Vector3Add(center, {-goalWidth, 0, 0});
        Vector3 p2 = Vector3Add(center, {goalWidth, 0, 0});
        Vector3 p3 = Vector3Add(center, {-goalWidth, goalHeight, 0});
        Vector3 p4 = Vector3Add(center, {goalWidth, goalHeight, 0});
        DrawLine3D(p1, p2, color);
        DrawLine3D(p1, p3, color);
        DrawLine3D(p2, p4, color);
        DrawLine3D(p3, p4, color);
    }

    void Draw() const {
        BeginDrawing();
        ClearBackground(SKYBLUE);
        BeginMode3D(cam);
        _sky.draw();
        world.Draw();
        DrawGoal(goalLeftCenter, RED);
        DrawGoal(goalRightCenter, BLUE);
        myTeam.DrawSelection(cam);
        EndMode3D();

        DrawText(TextFormat("Player: %d   Enemy: %d", scorePlayer, scoreEnemy),
                 20, 20, 20, BLACK);
        DrawText("WASD to move, SPACE to kick", 20, 50, 20, DARKGRAY);
        EndDrawing();
    }
};
