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
            Vector3 pos = {i - 5.0f, 0.5f, 0}; // spread on X axis
            RigidBody *p = new RigidBody(pos, 0.5f, 70.0f, false, teamColor);
            players[i].actor = p;
            world->AddBody(p);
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
            Vector3 pos = {i - 5.0f, 0.5f, 0}; // spread on X axis
            RigidBody *p = new RigidBody(pos, 0.5f, 70.0f, false, teamColor);
            players[i].actor=p;
            world->AddBody(p);
        }
        if (!isAI) activeController = new PlayerController();
        else {
            for (int i = 0; i < 11; i++)
                aiControllers[i]=(new AIController(ball));
        }
    }

    ~Team() {
        for (int i = 0; i < 11; i++) {
            world->removeBody(players[i].actor);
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
                aiControllers[i]->Update(players[i].actor, dt);
            else if (i == selectedIndex && activeController)
                activeController->Update(players[i].actor, dt);
        }
    }

void DrawSelection(const Camera3D &cam) const
{
    if (!players[selectedIndex].actor) return;

    Vector3 pos = players[selectedIndex].actor->pos;
    DrawCircle3D(pos, players[selectedIndex].actor->radius + 0.1f, {0, 1, 0}, 360, WHITE);
    
    // Add null checks for all players
    for (int i = 0; i < 11; i++)
    {
        if (!players[i].actor) continue;
        Vector2 screenPos = GetWorldToScreen(players[i].actor->pos, cam);
        DrawText3D(players[i].getName().c_str(), players[i].actor->pos, 0.3f, 1.0f, 1.0f, false, WHITE);
    }
}

private:
    AIController * aiControllers[11];
};