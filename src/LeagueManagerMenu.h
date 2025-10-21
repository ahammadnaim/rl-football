#pragma once
#include "raylib.h"
#include "LeagueManager.h"
#include "menu.h"

#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

class LeagueManagerMenu
{
private:
    int lNum = 0;
    bool isRunning = true;

    // helper to make a safe filename fragment from league name
    static std::string SanitizeFileName(const std::string &s)
    {
        std::string out;
        out.reserve(s.size());
        for (char c : s)
        {
            if (std::isalnum((unsigned char)c) || c == '-' || c == '_')
                out.push_back(c);
            else if (std::isspace((unsigned char)c))
                out.push_back('_');
            // drop other chars
        }
        if (out.empty()) out = "league";
        return out;
    }

    // Save all leagues to a simple list file and per-league files (text-based, minimal data: name)
    void SaveAllLeaguesToDisk(const std::string &listFilename = "leagues.lst")
    {
        std::ofstream listOut(listFilename);
        if (!listOut)
        {
            ShowMessage("Failed to open leagues list file for writing");
            return;
        }

        for (size_t i = 0; i < leagues.size(); ++i)
        {
            const League &lg = leagues[i];
            std::string name = lg.getName();
            listOut << name << "\n";

            // also write a per-league file with minimal info (expand as needed)
            std::string safe = SanitizeFileName(name);
            std::ostringstream fn;
            fn << "league_" << i + 1 << "_" << safe << ".txt";
            std::ofstream lof(fn.str());
            if (lof)
            {
                // currently saving only the name. Extend this block to serialize clubs, players, fixtures etc.
                lof << "Name: " << name << "\n";
                // TODO: add more serialization if League exposes suitable APIs
                lof.close();
            }
        }

        listOut.close();
        ShowMessage("Leagues saved");
    }

    // Load leagues from the simple list file written by SaveAllLeaguesToDisk.
    // This implementation expects a League constructor that accepts std::string (name).
    // If your League API differs, adapt this function to construct/populate League instances.
    void LoadLeaguesFromDisk(const std::string &listFilename = "leagues.lst")
    {
        std::ifstream listIn(listFilename);
        if (!listIn)
        {
            ShowMessage("No saved leagues found");
            return;
        }

        std::vector<League> loaded;
        std::string line;
        while (std::getline(listIn, line))
        {
            if (line.empty()) continue;
            // trim CR
            if (!line.empty() && line.back() == '\r') line.pop_back();

            // Construct League from name. Adjust if your League type uses different API.
            try
            {
                League lg(line); // assumes League has League(const std::string&)
                loaded.push_back(std::move(lg));
            }
            catch (...)
            {
                // fallback: try default construct and set name if available
                try
                {
                    League lg;
                    // try setName if present (silently ignored if not)
                    // lg.setName(line); // uncomment if League has setName()
                    loaded.push_back(std::move(lg));
                }
                catch (...)
                {
                    // if neither works, skip entry
                }
            }
        }
        listIn.close();

        if (loaded.empty())
        {
            ShowMessage("No valid leagues loaded");
            return;
        }

        // replace current in-memory leagues with loaded ones
        leagues = std::move(loaded);
        lNum = (int)leagues.size();
        ShowMessage("Leagues loaded");
    }

public:
    LeagueManagerMenu()
    {
        leagues.reserve(10);
        clubs.reserve(200);
        players.reserve(2200);
    }


    void ShowMainMenu()
    {
        while (isRunning && !WindowShouldClose())
        {
            BeginDrawing();
            ClearBackground(RAYWHITE);

            DrawText("Main Menu", 50, 50, 30, BLACK);
            Rectangle newLeagueButton = {50, 150, 300, 30};
            Rectangle loadLeagueButton = {50, 200, 300, 30};
            Rectangle saveAllButton = {50, 250, 300, 30};
            Rectangle loadFromDiskButton = {50, 300, 300, 30};
            Rectangle exitButton = {50, 350, 300, 30};

            DrawRectangleRec(newLeagueButton, LIGHTGRAY);
            DrawRectangleRec(loadLeagueButton, LIGHTGRAY);
            DrawRectangleRec(saveAllButton, LIGHTGRAY);
            DrawRectangleRec(loadFromDiskButton, LIGHTGRAY);
            DrawRectangleRec(exitButton, LIGHTGRAY);

            DrawText("1. New League", 50, 150, 20, BLACK);
            DrawText("2. Load League (in-memory)", 50, 200, 20, BLACK);
            DrawText("3. Save All Leagues to Disk", 50, 250, 20, BLACK);
            DrawText("4. Load Leagues from Disk", 50, 300, 20, BLACK);
            DrawText("5. Back to game", 50, 350, 20, BLACK);

            if (IsKeyPressed(KEY_ONE))
            {
                HandleNewLeague();
            }
            else if (IsKeyPressed(KEY_TWO))
            {
                HandleLoadLeague();
            }
            else if (IsKeyPressed(KEY_THREE))
            {
                SaveAllLeaguesToDisk();
            }
            else if (IsKeyPressed(KEY_FOUR) || IsKeyPressed(KEY_FIVE)) // support different key codes
            {
                // KEY_FOUR corresponds to the "4" key in other menus; check either
                LoadLeaguesFromDisk();
            }
            else if (IsKeyPressed(KEY_FIVE) || IsKeyPressed(KEY_ESCAPE))
            {
                // treat as exit
                isRunning = false;
            }

            // Check for mouse hover and clicks
            Vector2 mousePos = GetMousePosition();
            if (CheckCollisionPointRec(mousePos, newLeagueButton))
            {
                DrawRectangleRec(newLeagueButton, GRAY); // Highlight on hover
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                {
                    HandleNewLeague();
                }
            }
            if (CheckCollisionPointRec(mousePos, loadLeagueButton))
            {
                DrawRectangleRec(loadLeagueButton, GRAY); // Highlight on hover
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                {
                    HandleLoadLeague();
                }
            }
            if (CheckCollisionPointRec(mousePos, saveAllButton))
            {
                DrawRectangleRec(saveAllButton, GRAY);
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                {
                    SaveAllLeaguesToDisk();
                }
            }
            if (CheckCollisionPointRec(mousePos, loadFromDiskButton))
            {
                DrawRectangleRec(loadFromDiskButton, GRAY);
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                {
                    LoadLeaguesFromDisk();
                }
            }
            if (CheckCollisionPointRec(mousePos, exitButton))
            {
                DrawRectangleRec(exitButton, GRAY); // Highlight on hover
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                {
                    isRunning = false;
                }
            }
            EndDrawing();
        }
    }

    bool done() const { return !isRunning; }

private:

    void HandleNewLeague()
    {
        if (lNum >= 10)
        {
            ShowMessage("Max limit reached");
            return;
        }

        int cNum = createLeague();

        while (!WindowShouldClose())
        {
            BeginDrawing();
            ClearBackground(RAYWHITE);

            // Draw menu options
            DrawText("New League", 50, 50, 30, BLACK);
            Rectangle registerClubsButton = {50, 150, 200, 30};
            Rectangle autoRegisterButton = {50, 200, 200, 30};
            Rectangle backButton = {50, 250, 200, 30};

            DrawRectangleRec(registerClubsButton, LIGHTGRAY);
            DrawRectangleRec(autoRegisterButton, LIGHTGRAY);
            DrawRectangleRec(backButton, LIGHTGRAY);

            DrawText("Register Clubs", 60, 155, 20, BLACK);
            DrawText("Auto Register", 60, 205, 20, BLACK);
            DrawText("Back", 60, 255, 20, BLACK);

            // Check for mouse hover and clicks
            Vector2 mousePos = GetMousePosition();
            if (CheckCollisionPointRec(mousePos, registerClubsButton))
            {
                DrawRectangleRec(registerClubsButton, GRAY); // Highlight on hover
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                {
                    HandleManualRegistration(cNum);
                    break;
                }
            }
            if (CheckCollisionPointRec(mousePos, autoRegisterButton))
            {
                DrawRectangleRec(autoRegisterButton, GRAY); // Highlight on hover
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                {
                    HandleAutoRegistration(cNum);
                    break;
                }
            }
            if (CheckCollisionPointRec(mousePos, backButton))
            {
                DrawRectangleRec(backButton, GRAY); // Highlight on hover
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                {
                    leagues.pop_back();
                    break;
                }
            }

            // also allow keyboard shortcuts
            if (IsKeyPressed(KEY_ONE))
            {
                HandleManualRegistration(cNum);
                break;
            }
            if (IsKeyPressed(KEY_TWO))
            {
                HandleAutoRegistration(cNum);
                break;
            }
            if (IsKeyPressed(KEY_THREE))
            {
                leagues.pop_back();
                break;
            }

            EndDrawing();
        }
    }

    void HandleManualRegistration(int cNum)
    {
        ifstream pFile("Players.txt");
        int pNames = countNames(pFile);

        if (!pFile || pNames < cNum * 11)
        {
            ShowMessage("Players missing");
            pFile.close();
            return;
        }

        registerClubs(cNum, pFile);
        pFile.close();
        generateFixture(leagues.back());

        lNum++;
    }

    void HandleAutoRegistration(int cNum)
    {
        ifstream cFile("Clubs.txt");
        ifstream pFile("Players.txt");

        int cNames = countNames(cFile);
        int pNames = countNames(pFile);

        if (!cFile || cNames < cNum)
        {
            ShowMessage("Clubs missing");
            cFile.close();
            pFile.close();
            return;
        }

        if (!pFile || pNames < cNum * 11)
        {
            ShowMessage("Players missing");
            cFile.close();
            pFile.close();
            return;
        }

        registerClubs(cNum, cFile, pFile);
        cFile.close();
        pFile.close();
        generateFixture(leagues.back());

        lNum++;
    }

    void HandleLoadLeague()
    {
        while (!WindowShouldClose())
        {
            BeginDrawing();
            ClearBackground(RAYWHITE);

            DrawText("Load League", 50, 50, 30, BLACK);

            if (leagues.empty())
            {
                DrawText("No leagues found", 50, 150, 20, RED);
                DrawText("Click or press any key to continue...", 50, 190, 20, BLACK);
                EndDrawing();
                // wait for input
                while (!WindowShouldClose())
                {
                    if (IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON))
                        break;
                }
                return;
            }

            int y = 150;
            std::vector<Rectangle> leagueRects;
            leagueRects.reserve(leagues.size() + 1);
            for (size_t i = 0; i < leagues.size(); i++)
            {
                Rectangle r = {50.0f, (float)y, 400.0f, 28.0f};
                leagueRects.push_back(r);
                DrawRectangleRec(r, LIGHTGRAY);
                DrawText(TextFormat("%d. %s", (int)i + 1, leagues[i].getName().c_str()), 60, y + 2, 20, BLACK);
                y += 35;
            }
            // Back button
            Rectangle backRect = {50.0f, (float)y, 200.0f, 28.0f};
            leagueRects.push_back(backRect);
            DrawRectangleRec(backRect, LIGHTGRAY);
            DrawText(TextFormat("%d. Back", (int)leagues.size() + 1), 60, y + 2, 20, BLACK);

            // Input handling (mouse + keyboard)
            Vector2 mousePos = GetMousePosition();
            for (size_t i = 0; i < leagueRects.size(); ++i)
            {
                if (CheckCollisionPointRec(mousePos, leagueRects[i]))
                {
                    DrawRectangleRec(leagueRects[i], GRAY); // highlight
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                    {
                        if (i < leagues.size())
                        {
                            HandleLeagueMenu(leagues[i]);
                            break;
                        }
                        else
                        {
                            // back clicked
                            break;
                        }
                    }
                }
            }

            // keyboard shortcuts for first few entries (if present)
            if (IsKeyPressed(KEY_ONE) && leagues.size() >= 1)
            {
                HandleLeagueMenu(leagues[0]);
            }
            else if (IsKeyPressed(KEY_TWO) && leagues.size() >= 2)
            {
                HandleLeagueMenu(leagues[1]);
            }
            else if (IsKeyPressed(KEY_THREE) && (size_t)3 <= leagues.size())
            {
                HandleLeagueMenu(leagues[2]);
            }
            else if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE))
            {
                // treat as Back
                break;
            }

            EndDrawing();
        }
    }

    void HandleLeagueMenu(League &league)
    {
        while (!WindowShouldClose())
        {
            BeginDrawing();
            ClearBackground(RAYWHITE);

            DrawText(league.getName().c_str(), 50, 50, 30, BLACK);
            DrawText("1. Enter Match", 50, 150, 20, BLACK);
            DrawText("2. Complete Season", 50, 200, 20, BLACK);
            DrawText("3. Match History", 50, 250, 20, BLACK);
            DrawText("4. Standings", 50, 300, 20, BLACK);
            DrawText("5. Top Players", 50, 350, 20, BLACK);
            DrawText("6. Back", 50, 400, 20, BLACK);
            DrawText("7. Save League to Disk", 50, 450, 20, BLACK);

            if (IsKeyPressed(KEY_ONE))
            {
                enterMatch(league);
            }
            else if (IsKeyPressed(KEY_TWO))
            {
                completeSeason(league);
            }
            else if (IsKeyPressed(KEY_THREE))
            {
                showMatchHistory(league);
            }
            else if (IsKeyPressed(KEY_FOUR))
            {
                showStandings(league);
            }
            else if (IsKeyPressed(KEY_FIVE))
            {
                showTopPlayers(league);
            }
            else if (IsKeyPressed(KEY_SIX))
            {
                break;
            }
            else if (IsKeyPressed(KEY_SEVEN))
            {
                // Save this single league to disk (basic)
                SaveSingleLeagueToDisk(league);
            }

            EndDrawing();
        }
    }

    // save a single league (basic serialization: name only). Customize to serialize full league data.
    void SaveSingleLeagueToDisk(const League &league)
    {
        std::string name = league.getName();
        std::string safe = SanitizeFileName(name);
        std::ostringstream fn;
        fn << "league_single_" << safe << ".txt";
        std::ofstream out(fn.str());
        if (!out)
        {
            ShowMessage("Failed to save league");
            return;
        }
        out << "Name: " << name << "\n";
        // TODO: add more detailed serialization if League exposes the necessary APIs
        out.close();
        ShowMessage("League saved");
    }

    void ShowMessage(const char *message)
    {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText(message, 50, 50, 30, RED);
        DrawText("Press any key to continue...", 50, 100, 20, BLACK);
        EndDrawing();

        while (IsKeyPressed(KEY_NULL))
        {
            // Wait for user input
        }
    }
};