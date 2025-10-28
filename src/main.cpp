#include "Menu.hpp"
#include "Game.h"
#include "persistance.h"

using namespace std;

int chosenclubindex = 0;
int main()
{
    // --- Raylib Init ---
    const int screenWidth = 800;
    const int screenHeight = 600;
    InitWindow(screenWidth, screenHeight, "League Manager - raygui");
    SetTargetFPS(60);

    // --- Original Data Init ---
    leagues.reserve(10);
    clubs.reserve(200);
    players.reserve(2200);
    // Use a custom raygui style (optional)
    GuiLoadStyleDefault(); 

    // --- Main Game Loop ---
    while (!WindowShouldClose())
    {

        // --- Drawing ---
        BeginDrawing();
        ClearBackground(GetColor(GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));

        if (!_isingame)
        {
            switch (currentState)
            {
            case MAIN_MENU:
                DrawMainMenu();
                break;
            case NEW_LEAGUE_SETUP:
                DrawNewLeagueSetup();
                break;
            case NEW_LEAGUE_REGISTER:
                DrawNewLeagueRegister();
                break;
            case LOAD_LEAGUE_SELECT:
                DrawLoadLeague();
                break;
            case LEAGUE_MENU:
                DrawLeagueMenu();
                break;
            case SHOW_STANDINGS:
                DrawStandings();
                break;
            case SHOW_HISTORY:
                DrawMatchHistory();
                break;
            case SHOW_TOP_PLAYERS:
                DrawTopPlayers();
                break;
            }
        }
        DrawModals();
        DrawGame();

        EndDrawing();
    }

    CloseWindow();
    return 0;
}