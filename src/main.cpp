#include "raylib.h"
#include "mini_physics.h"
#include "sky.h"
#include "game.h"

int main() {
    InitWindow(1280, 720, "Raylib Football Physics Game");
    SetTargetFPS(60);

    Game game;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        game.Update(dt);
        game.Draw();
    }

    CloseWindow();
    return 0;

}
