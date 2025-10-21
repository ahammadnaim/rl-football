#pragma once
#include "club.h"
#include "ai.h"
#include "util.h"


class Team
{

public:
    Controller *activeController = nullptr;
    int selectedIndex = 0;
    Color teamColor;
    bool isAI = false;
    Player players[11];
    PhysicsWorld *world;

    Team(Color c, PhysicsWorld *_world, RigidBody *ball, const std::vector<Player*>& teamPlayers, bool _isAI=false) 
        : teamColor(c), isAI(_isAI), world(_world)
    {
        for (int i = 0; i < 11; i++) {
            if(teamPlayers[i] == nullptr)  
                players[i] = Player();
            else
                players[i] = *teamPlayers[i];
            Vector3 pos = {i - 5.0f, 1.0f, 0}; // spread on X axis
            if(isAI) pos.z *= -1.0f; // mirror for AI team
/*             if(!isAI && i == 0) pos.z = -5.0f; // goalkeeper back
            else if(!isAI && (i == 3 || i ==4)) pos.z = -2.0f; // defenders back
            else if(isAI && i == 0) pos.z = 5.0f; // AI goalkeeper back
            else if(isAI && (i ==3 || i ==4)) pos.z = 2.0f; // AI defenders back */
            if(!isAI) {
                world->bodies[i+1] = RigidBody(pos, 0.5f, 70.0f, false, teamColor);
                players[i].actor = &world->bodies[i+1];
            } else {
                world->bodies[i+12] = RigidBody(pos, 0.5f, 70.0f, false, teamColor);
                players[i].actor = &world->bodies[i+12];
            }
        }

        if (!isAI) {
            activeController = new PlayerController();
        } else {
            for (int i = 0; i < 11; i++) {
                aiControllers[i] = new AIController(ball);
            }
        }
    }
    Team(Color c, PhysicsWorld *_world, RigidBody *ball, bool _isAI=false) : teamColor(c)
    {
        isAI=_isAI;
        world=_world;
        
        for (int i = 0; i < 11; i++)
        {
            players[i] = Player();
            Vector3 pos = {i - 5.0f, 1.5f, 0}; 
            if(isAI) pos.z *= -1.0f;
            if(!isAI) {
                world->bodies[i+1] = RigidBody(pos, 0.5f, 70.0f, false, teamColor);
                players[i].actor = &world->bodies[i+1];
            } else {
                world->bodies[i+12] = RigidBody(pos, 0.5f, 70.0f, false, teamColor);
                players[i].actor = &world->bodies[i+12];
            }
        }
        if (!isAI) activeController = new PlayerController();
        else {
            for (int i = 0; i < 11; i++)
                aiControllers[i]=(new AIController(ball));
        }        
    }

    void SelectPlayerByMouse(const Camera3D &cam)
    {
        Vector2 mouse = GetMousePosition();
        float closestDist = 999999;
        int closestIndex = -1;

        for (int i = 0; i < 11; i++)
        {
            if (!players[i].actor) continue;
            Vector2 screenPos = GetWorldToScreen(players[i].actor->pos, cam);
            float dist = Vector2Distance(screenPos, mouse);
            if (dist < 30 && dist < closestDist)
            {
                closestDist = dist;
                closestIndex = i;
            }
        }

        if (closestIndex >= 0)
            selectedIndex = closestIndex;
    }

    void Update(float dt)
    {
        for (int i = 0; i < 11; i++)
        {
            if (!players[i].actor) continue;
            if (isAI) 
                aiControllers[i]->Update(&players[i], dt);
            else if (i == selectedIndex && activeController)
                activeController->Update(&players[i], dt);
        }
    }

void UpdateCamera(Camera3D &cam) {
    if(isAI) return; // No camera update for AI teams
    if (!players[selectedIndex].actor) return;

    // Update camera to follow selected player in 3rd person
    if (players[selectedIndex].actor) {
        Vector3 targetPos = players[selectedIndex].actor->pos;
        Vector3 cameraOffset = {-5.0f, 3.0f, 0.0f}; // Behind and above player
        
        // Get mouse movement for rotation
        Vector2 mouseDelta = GetMouseDelta();
        float sensitivity = 0.003f;
        
        // Rotate offset based on player's facing direction
        float anglex = mouseDelta.x * sensitivity;
        float angley = mouseDelta.y * sensitivity;
        Vector3 rotatedOffset = {
            cameraOffset.x * cosf(anglex) - cameraOffset.z * sinf(anglex),
            cameraOffset.y,
            cameraOffset.x * sinf(angley) + cameraOffset.z * cosf(angley)
        };
        
        // Set camera position and target
        cam.position = Vector3Add(targetPos, rotatedOffset);
        cam.target = targetPos;
    }
}
void DrawSelection(const Camera3D &cam) const
{


    Vector3 pos = players[selectedIndex].actor->pos;
    DrawCircle3D(pos, players[selectedIndex].actor->radius + 0.1f, {0, 1, 0}, 360, WHITE);
    
    // Add null checks for all players
    for (int i = 0; i < 11; i++)
    {
        if (!players[i].actor) continue;
        Vector2 screenPos = GetWorldToScreen(players[i].actor->pos, cam);
        // position slightly above the player's head
        Vector3 labelWorld = players[i].actor->pos;
        labelWorld.y += players[i].actor->radius + 0.35f;

        // project to screen (billboard facing camera)
        Vector2 screenPos2 = GetWorldToScreen(labelWorld, cam);

        // skip if off-screen
        int sw = GetScreenWidth(), sh = GetScreenHeight();
        if (screenPos.x < -50 || screenPos.x > sw + 50 || screenPos.y < -50 || screenPos.y > sh + 50) continue;

        const std::string &name = players[i].getName();
        Font font = GetFontDefault();
        float fontSize = 12.0f;
        Vector2 textSize = MeasureTextEx(font, name.c_str(), fontSize, 1.0f);
        Vector2 textPos = { screenPos.x - textSize.x * 0.5f, screenPos.y - textSize.y * 0.5f };

        DrawTextEx(font, name.c_str(), textPos, fontSize, 1.0f, WHITE);
    }
}

private:
    AIController * aiControllers[11];
};