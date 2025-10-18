#pragma once
#include "sky.h"
#include "mini_physics.h"
#include "team.h"
#include "menu.h"

class Game
{
private:
    Camera3D cam{};
    PhysicsWorld world;
    sky _sky;

    RigidBody ball;
    Team enemyTeam = Team(RED, &world, &ball, true);
    Team myTeam = Team(BLUE, &world, &ball);
    TeamSelectionMenu *teamSelection = nullptr;
    LeagueManagerMenu *leagueManager = nullptr;

    // Match & timer
    float matchTimeLeft = 90.0f;          // seconds
    int matchDurationSeconds = 90;        // default match length
    int winningScore = 5;                 // immediate win condition
    bool isSelectingTeams = true;
    bool isManagingLeague = true;
    bool matchActive = false;
    bool matchEnded = false;
    std::string matchWinner;              // "Player", "Enemy" or "Draw"

    // Goals
    Vector3 goalLeftCenter{0, 1.5f, -10};
    Vector3 goalRightCenter{0, 1.5f, 10};
    float goalWidth = 3.0f;
    float goalHeight = 2.5f;
    int scorePlayer = 0;
    int scoreEnemy = 0;

public:
    Game() : world(-9.8f, 0.6f, 0.94f),
             ball({0, 2, 0}, 0.3f, 0.43f, false, WHITE)
    {
        cam.position = {0, 8, 16};
        cam.target = {0, 0, 0};
        cam.up = {0, 1, 0};
        cam.fovy = 45;
        cam.projection = CAMERA_PERSPECTIVE;

        world.AddPlane({0, 1, 0}, 0.0f, GREEN);
        world.AddBody(&ball);

        // --- Field boundaries ---
        // Adjust these to match your field size
        const float fieldHalfWidth = 8.0f;   // x +/- bounds
        const float fieldHalfLength = 12.0f; // z +/- bounds
        const Color wallColor = DARKGRAY;

        // Left wall  (x = -fieldHalfWidth)
        world.AddPlane({ 1, 0, 0 }, fieldHalfWidth, wallColor);
        // Right wall (x = +fieldHalfWidth)
        world.AddPlane({ -1, 0, 0 }, fieldHalfWidth, wallColor);
        // Back wall  (z = -fieldHalfLength)
        world.AddPlane({ 0, 0, 1 }, fieldHalfLength, wallColor);
        // Front wall (z = +fieldHalfLength)
        world.AddPlane({ 0, 0, -1 }, fieldHalfLength, wallColor);

        // Safety: if the ball ever goes clearly outside the field, reset it to center.
        // (This uses a post-step callback on PhysicsWorld; rename/adapt if your API differs.)
        world.AddPostStepCallback([this]()
        {
            const float oobMargin = 1.0f; // allow small overlap before resetting
            if (fabs(ball.pos.x) > fieldHalfWidth + oobMargin ||
            fabs(ball.pos.z) > fieldHalfLength + oobMargin ||
            ball.pos.y < -5.0f) // fell through the world
            {
            ResetBall();
            }
        });
    }

    void ResetBall()
    {
        ball.pos = {0, 2, 0};
        ball.vel = {0, 0, 0};
    }

    void StartMatch()
    {
        scorePlayer = 0;
        scoreEnemy = 0;
        matchTimeLeft = float(matchDurationSeconds);
        matchActive = true;
        matchEnded = false;
        matchWinner.clear();
        ResetBall();
    }

    void EndMatch(const std::string &winner)
    {
        matchActive = false;
        matchEnded = true;
        matchWinner = winner;
        // If a LeagueManager was used it could be notified here, e.g.:
        // if (leagueManager) leagueManager->RecordResult(winner, scorePlayer, scoreEnemy);
    }

    void HandleInput()
    {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !matchEnded && !isSelectingTeams && !isManagingLeague)
            myTeam.SelectPlayerByMouse(cam);

        if (IsKeyPressed(KEY_SPACE) && matchActive)
            ball.vel = Vector3Add(ball.vel, {0, 3, -6});

        // Restart match after it ended
        if (matchEnded && IsKeyPressed(KEY_R))
        {
            StartMatch();
        }
    }

    void CheckGoals()
    {
        if (!matchActive) return;

        if (fabs(ball.pos.x - goalLeftCenter.x) < goalWidth &&
            ball.pos.y < goalHeight &&
            ball.pos.z < goalLeftCenter.z + 0.5f && ball.pos.z > goalLeftCenter.z - 0.5f)
        {
            scorePlayer++;
            ResetBall();
            if (scorePlayer >= winningScore)
            {
                EndMatch("Player");
            }
        }
        if (fabs(ball.pos.x - goalRightCenter.x) < goalWidth &&
            ball.pos.y < goalHeight &&
            ball.pos.z < goalRightCenter.z + 0.5f && ball.pos.z > goalRightCenter.z - 0.5f)
        {
            scoreEnemy++;
            ResetBall();
            if (scoreEnemy >= winningScore)
            {
                EndMatch("Enemy");
            }
        }
    }

    void Update(float dt)
    {
        HandleInput();

        // League manager stage (before team selection)
        if (isManagingLeague)
        {
            if (leagueManager == nullptr)
            {
                leagueManager = new LeagueManagerMenu(); // construct as appropriate
            }
            // Assume LeagueManagerMenu exposes "done" flag and possibly selected settings
            if (leagueManager->done)
            {
                // Optionally read league settings (match duration, winning score)
                matchDurationSeconds = leagueManager->GetMatchDurationSeconds();
                winningScore = leagueManager->GetWinningScore();

                delete leagueManager;
                leagueManager = nullptr;
                isManagingLeague = false;
                isSelectingTeams = true;
            }
            return; // Skip regular game update while in league manager
        }

        // Team selection stage
        if (isSelectingTeams)
        {
            if (teamSelection == nullptr)
            {
                teamSelection = new TeamSelectionMenu(players); // your players vector
            }
            if (teamSelection->teamselectiondone)
            {
                std::vector<Player *> team1Players = teamSelection->GetTeam1Players();
                std::vector<Player *> team2Players = teamSelection->GetTeam2Players();

                myTeam = Team(BLUE, &world, &ball, team1Players, false);
                enemyTeam = Team(RED, &world, &ball, team2Players, true);

                delete teamSelection;
                teamSelection = nullptr;
                isSelectingTeams = false;

                // start match after teams chosen
                StartMatch();
            }
            return; // Skip regular game update while selecting
        }

        // Regular game update (only when match is active or in play)
        if (matchActive)
        {
            // update match timer
            matchTimeLeft -= dt;
            if (matchTimeLeft <= 0.0f)
            {
                // time expired -> decide winner by score
                if (scorePlayer > scoreEnemy) EndMatch("Player");
                else if (scoreEnemy > scorePlayer) EndMatch("Enemy");
                else EndMatch("Draw");
            }
        }

        myTeam.Update(dt);
        enemyTeam.Update(dt);
        world.Step(dt);

        CheckGoals();
    }

    void DrawGoal(const Vector3 &center, Color color) const
    {
        Vector3 p1 = Vector3Add(center, {-goalWidth, 0, 0});
        Vector3 p2 = Vector3Add(center, {goalWidth, 0, 0});
        Vector3 p3 = Vector3Add(center, {-goalWidth, goalHeight, 0});
        Vector3 p4 = Vector3Add(center, {goalWidth, goalHeight, 0});
        DrawLine3D(p1, p2, color);
        DrawLine3D(p1, p3, color);
        DrawLine3D(p2, p4, color);
        DrawLine3D(p3, p4, color);
    }

    void Draw() const
    {
        BeginDrawing();
        ClearBackground(SKYBLUE);
        BeginMode3D(cam);
        _sky.draw();
        world.Draw();
        DrawGoal(goalLeftCenter, RED);
        DrawGoal(goalRightCenter, BLUE);
        myTeam.DrawSelection(cam);
        EndMode3D();

        // Draw league manager or team selection UI if active
        if (isManagingLeague)
        {
            leagueManager ? leagueManager->DrawMenu() : void();
        }
        else if (isSelectingTeams)
        {
            teamSelection ? teamSelection->DrawSelectionMenu() : void();
        }

        // HUD: scores, timer, instructions
        DrawText(TextFormat("Player: %d   Enemy: %d", scorePlayer, scoreEnemy),
                 20, 20, 20, BLACK);

        int timeSecs = (int)std::max(0.0f, matchTimeLeft);
        int minutes = timeSecs / 60;
        int seconds = timeSecs % 60;
        DrawText(TextFormat("Time: %02d:%02d", minutes, seconds), 20, 50, 20, BLACK);

        if (matchActive)
            DrawText("WASD to move, SPACE to kick", 20, 80, 20, DARKGRAY);
        else if (matchEnded)
            DrawText(TextFormat("Match ended: %s  (Press R to restart)", matchWinner.c_str()), 20, 80, 20, DARKGRAY);

        EndDrawing();
    }
};
