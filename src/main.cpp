#include "raylib.h"
#include "mini_physics.h"
#include "sky.h"

int main() {
    InitWindow(1280, 720, "Raylib Football Physics Mini Engine");
    SetTargetFPS(60);
    sky _sky;

    Camera3D cam = { 0 };
    cam.position = { 0, 8, 16 };
    cam.target = { 0, 0, 0 };
    cam.up = { 0, 1, 0 };
    cam.fovy = 45;
    cam.projection = CAMERA_PERSPECTIVE;

    PhysicsWorld world;
    world.AddPlane({0,1,0}, 0.0f, GREEN);  // ground

    RigidBody ball({0, 2, 0}, 0.3f, 0.43f, false, WHITE);
    RigidBody player({0, 0.5f, 2}, 0.5f, 70.0f, false, BLUE);
    RigidBody enemy({1, 0.5f, -2}, 0.5f, 70.0f, false, RED);

    world.AddBody(&ball);
    world.AddBody(&player);
    world.AddBody(&enemy);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // Simple controls
        Vector3 move = {0};
        if (IsKeyDown(KEY_W)) move.z -= 1;
        if (IsKeyDown(KEY_S)) move.z += 1;
        if (IsKeyDown(KEY_A)) move.x -= 1;
        if (IsKeyDown(KEY_D)) move.x += 1;

        if (Vector3Length(move) > 0)
            player.vel = Vector3Scale(Vector3Normalize(move), 5.0f);

        if (IsKeyPressed(KEY_SPACE))  // kick ball
            ball.vel = Vector3Add(ball.vel, {0, 3, -6});

        world.Step(dt);

        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode3D(cam);
        _sky.draw(cam);
        world.Draw();
        EndMode3D();
        DrawText("WASD to move, SPACE to kick", 20, 20, 20, BLACK);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
