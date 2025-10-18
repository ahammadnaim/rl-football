#pragma once
#include "controller.h"
#include "player.h"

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

