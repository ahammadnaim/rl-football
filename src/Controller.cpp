#include "controller.h"

    void PlayerController::Update(Player *player, float dt)
    {
        if (!player || !player->actor) return; // Safety check

        Vector3 move = {0, 0, 0};
        if (IsKeyDown(KEY_W))
            move.z -= 1;
        if (IsKeyDown(KEY_S))
            move.z += 1;
        if (IsKeyDown(KEY_A))
            move.x -= 1;
        if (IsKeyDown(KEY_D))
            move.x += 1;

        // Apply velocity to the player's RigidBody ('actor')
        if (Vector3Length(move) > 0)
            player->actor->vel = Vector3Scale(Vector3Normalize(move), 5.0f);
        else
            // Stop horizontal movement if no key pressed
            // (keeps vertical velocity from gravity/jumps)
            player->actor->vel = {0, player->actor->vel.y, 0}; 

        if (IsKeyPressed(KEY_SPACE))
            // Apply kick/jump velocity to the actor
            player->actor->vel = Vector3Add(player->actor->vel, {0, 3, -6}); // kick example
    }

void UpdateThirdPersonCamera(Camera3D& camera, const Player* targetPlayer)
{
    // Do nothing if there is no valid player to follow
    if (!targetPlayer || !targetPlayer->actor) return;

    // Define the camera's offset from the player
    // {x, y, z} -> {0, 8 units up, 12 units behind}
    static const Vector3 cameraOffset = {0.0f, 8.0f, 12.0f};

    // Camera target is the player's position
    camera.target = targetPlayer->actor->pos;
    
    // Camera position is the player's position + the offset
    camera.position = Vector3Add(targetPlayer->actor->pos, cameraOffset);

    // Keep camera upright
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = 45.0f; // Field of view
    camera.projection = CAMERA_PERSPECTIVE;
}
