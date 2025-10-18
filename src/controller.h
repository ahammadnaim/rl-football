#pragma once
#include "raylib.h"
#include "raymath.h"
#include "mini_physics.h"
#include <vector>

class Controller
{
public:
    virtual void Update(Player *player, float dt) = 0;
};

class PlayerController : public Controller
{
public:
    void Update(Player *player, float dt) override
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
            player->actor->vel = Vector3Scale(Vector3Normalize(move), 5.0f);

        if (IsKeyPressed(KEY_SPACE))
            player->actor->vel = Vector3Add(player->actor->vel, {0, 3, -6}); // kick example
    }
};
