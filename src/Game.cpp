#include "Game.h"
 
Game::Game() : world(-9.8f, 0.6f, 0.94f),
            ball({0, 2, 0}, 0.3f, 0.43f, false, WHITE)
{
    cam.position = {0, 8, 16};
    cam.target = {0, 0, 0};
    cam.up = {0, 1, 0};
    cam.fovy = 45;
    cam.projection = CAMERA_PERSPECTIVE;

    world.AddPlane({0, 1, 0}, 0.0f, GREEN);
    world.AddBody(&ball);
    
    world.AddPlane({ 1, 0, 0 }, fieldHalfWidth, wallColor);
    world.AddPlane({ -1, 0, 0 }, fieldHalfWidth, wallColor);
    world.AddPlane({ 0, 0, 1 }, fieldHalfLength, wallColor);
    world.AddPlane({ 0, 0, -1 }, fieldHalfLength, wallColor);
}

void Game::ResetBall() {
    ball.pos = {0, 2, 0};
    ball.vel = {0, 0, 0};
}
void Game::ResetMatch() {
    scorePlayer = 0;
    scoreEnemy = 0;
    matchTimeLeft = matchDuration;
    matchended = false;
    ResetBall();
    myTeam.ResetPositions(-5.0f);
    enemyTeam.ResetPositions(5.0f);
}

void Game::HandleInput() {
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) myTeam.SelectPlayerByMouse(cam);
    
}

void Game::CheckGoals() {
    if (fabs(ball.pos.x - goalLeftCenter.x) < goalWidth &&
        ball.pos.y < goalHeight &&
        ball.pos.z < goalLeftCenter.z + 0.5f && ball.pos.z > goalLeftCenter.z - 0.5f) {
        scorePlayer++;
        ResetBall();
    }
    
    if (fabs(ball.pos.x - goalRightCenter.x) < goalWidth &&
        ball.pos.y < goalHeight &&
        ball.pos.z < goalRightCenter.z + 0.5f && ball.pos.z > goalRightCenter.z - 0.5f) {
        scoreEnemy++;
        ResetBall();
    }
}

void Game::Update(float dt) {
    if(!matchended) {
        HandleInput();
        myTeam.Update(dt, cam);
        enemyTeam.Update(dt, cam);
        world.Step(dt);

        CheckGoals();

        const float oobMargin = 1.0f;
        if (fabs(ball.pos.x) > fieldHalfWidth + oobMargin ||
        fabs(ball.pos.z) > fieldHalfLength + oobMargin ||
        ball.pos.y < -5.0f) 
        {
            ResetBall();
        }
    }
    matchTimeLeft -= dt;
    if (matchTimeLeft < 0)
        matchended = true;
}

void Game::DrawGoal(const Vector3& center, Color color) const {
    Vector3 p1 = Vector3Add(center, {-goalWidth, 0, 0});
    Vector3 p2 = Vector3Add(center, {goalWidth, 0, 0});
    Vector3 p3 = Vector3Add(center, {-goalWidth, goalHeight, 0});
    Vector3 p4 = Vector3Add(center, {goalWidth, goalHeight, 0});
    DrawLine3D(p1, p2, color);
    DrawLine3D(p1, p3, color);
    DrawLine3D(p2, p4, color);
    DrawLine3D(p3, p4, color);
}

void Game::Draw() const {
    BeginDrawing();
    ClearBackground(SKYBLUE);
    BeginMode3D(cam);
    world.Draw();
    DrawGoal(goalLeftCenter, RED);
    DrawGoal(goalRightCenter, BLUE);
    myTeam.DrawSelection(cam);
    EndMode3D();

    DrawText(TextFormat("Player: %d   Enemy: %d", scorePlayer, scoreEnemy),
                20, 20, 20, BLACK);
    DrawText("WASD to move, SPACE to kick", 20, 50, 20, DARKGRAY);
    int timeremains = (int) max(0.0f, matchTimeLeft);
    DrawText(TextFormat("Time left %d seconds", timeremains), 20, 80, 20, DARKGRAY);
    if (matchended)
    {
        if (scorePlayer>scoreEnemy)
        {
            DrawText("You Win!", 50, 100, 50, DARKGRAY);
        } else if (scorePlayer<scoreEnemy)
        {
            DrawText("You Loose!", 50, 100, 50, DARKGRAY);
        } else
        {
            DrawText("Match Draw!", 50, 100, 50, DARKGRAY);
        }
        
    }
    
    EndDrawing();
}