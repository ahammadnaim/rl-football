#pragma once
#include "raylib.h"
#include "raymath.h"
#include "mini_physics.h"
#include <vector>

class Controller
{
public:
    virtual void Update(RigidBody *player, float dt) = 0;
};

class PlayerController : public Controller
{
public:
    void Update(RigidBody *player, float dt) override
    {
        Vector3 move = {0, 0, 0};
        if (IsKeyDown(KEY_W))
            move.z -= 1;
        if (IsKeyDown(KEY_S))
            move.z += 1;
        if (IsKeyDown(KEY_A))
            move.x -= 1;
        if (IsKeyDown(KEY_D))
            move.x += 1;

        if (Vector3Length(move) > 0)
            player->vel = Vector3Scale(Vector3Normalize(move), 5.0f);

        if (IsKeyPressed(KEY_SPACE))
            player->vel = Vector3Add(player->vel, {0, 3, -6}); // kick example
    }
};

class AIController : public Controller
{
public:
    RigidBody *ball;

    AIController(RigidBody *b) : ball(b) {}

    void Update(RigidBody *player, float dt) override
    {
        if (!ball)
            return;
        Vector3 dir = Vector3Subtract(ball->pos, player->pos);
        dir.y = 0; // move only on XZ plane
        if (Vector3Length(dir) > 0.1f)
            player->vel = Vector3Scale(Vector3Normalize(dir), 4.0f); // AI speed
        else
            player->vel = {0, 0, 0};
    }
};

class Team
{
public:
    RigidBody* players[11];
    Controller *activeController = nullptr;
    int selectedIndex = 0;
    Color teamColor;
    bool isAI = false;

    Team(Color c, PhysicsWorld &world, RigidBody *ball, bool _isAI=false) : teamColor(c)
    {
        isAI=_isAI;
        for (int i = 0; i < 11; i++)
        {
            Vector3 pos = {i - 5.0f, 0.5f, 0}; // spread on X axis
            RigidBody *p = new RigidBody(pos, 0.5f, 70.0f, false, teamColor);
            players[i]=p;
            world.AddBody(p);
        }
        if (!isAI) activeController = new PlayerController();
        else {
            for (int i = 0; i < 11; i++)
                aiControllers[i]=(new AIController(ball));
        }
    }

    ~Team()
    {
        delete activeController;
        for (auto *ai : aiControllers)
            delete ai;
    }

    void SelectPlayerByMouse(const Camera3D &cam)
    {
        Vector2 mouse = GetMousePosition();
        float closestDist = 999999;
        int closestIndex = -1;

        for (int i = 0; i < 11; i++)
        {
            Vector2 screenPos = GetWorldToScreen(players[i]->pos, cam);
            float dist = Vector2Distance(screenPos, mouse);
            if (dist < 30 && dist < closestDist)
            {
                closestDist = dist;
                closestIndex = i;
            }
        }

        if (closestIndex >= 0)
            selectedIndex = closestIndex;
    }

    void Update(float dt)
    {
        for (int i = 0; i < 11; i++)
        {
            if (isAI)
                aiControllers[i]->Update(players[i], dt);
            else if (i == selectedIndex)
                activeController->Update(players[i], dt);
        }
    }

    void DrawSelection(const Camera3D &cam) const
    {
        Vector3 pos = players[selectedIndex]->pos;
        DrawCircle3D(pos, players[selectedIndex]->radius + 0.1f, {0, 1, 0}, 360, WHITE);
    }

private:
    AIController * aiControllers[11];
};
