#include "raylib.h"
#include "mini_physics.h"
#include "sky.h"
#include "game.h"
#include "LeagueManager.h"

using namespace std;



int main() {
    InitWindow(1280, 720, "Raylib Football Game");
    SetTargetFPS(60);
    ifstream nameFile("src/Players.txt");
    loadplayerNames(nameFile);
    nameFile.close();

    Game game;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        game.Update(dt);
        game.Draw();
    }

    CloseWindow();
    return 0;

}
