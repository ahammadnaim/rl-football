#include "controller.h"

// --- Team class ---
Team::Team(Color c, PhysicsWorld &world, RigidBody *ball, bool _isAI, float zPos)
    : teamColor(c), isAI(_isAI)
{
    zPos = (isAI) ? 5.0f : -5.0f;
    Position roles[11] = {GK, DEF, DEF, DEF, DEF, MID, MID, MID, FW, FW, FW};
    Vector3 startPos[11] = {
        {0.0f, 0.5f, zPos * 0.8f}, {-6.0f, 0.5f, zPos * 0.6f},
        {-2.0f, 0.5f, zPos * 0.6f}, {2.0f, 0.5f, zPos * 0.6f},
        {6.0f, 0.5f, zPos * 0.6f}, {-4.0f, 0.5f, zPos * 0.3f},
        {0.0f, 0.5f, zPos * 0.3f}, {4.0f, 0.5f, zPos * 0.3f},
        {-5.0f, 0.5f, zPos * 0.1f}, {0.0f, 0.5f, zPos * 0.1f},
        {5.0f, 0.5f, zPos * 0.1f}
    };

    for (int i = 0; i < 11; i++)
    {
        RigidBody *pBody = new RigidBody(startPos[i], 0.5f, 70.0f, false, teamColor);
        world.AddBody(pBody);
        string pName = "Player " + to_string(i) + (isAI ? " (AI)" : " (Human)");
        players[i] = new Player(pName, roles[i], nullptr, pBody);
    }

    if (!isAI)
    {
        activeController = new PlayerController();
        selectedIndex = 6;
    }
    else
    {
        for (int i = 0; i < 11; i++)
            aiControllers[i] = new AIController(ball, players);
    }
}

Team::~Team() {}

void Team::ResetPositions(float zPos)
{
    Vector3 startPos[11] = {
        {0.0f, 0.5f, zPos * 0.8f}, {-6.0f, 0.5f, zPos * 0.6f},
        {-2.0f, 0.5f, zPos * 0.6f}, {2.0f, 0.5f, zPos * 0.6f},
        {6.0f, 0.5f, zPos * 0.6f}, {-4.0f, 0.5f, zPos * 0.3f},
        {0.0f, 0.5f, zPos * 0.3f}, {4.0f, 0.5f, zPos * 0.3f},
        {-5.0f, 0.5f, zPos * 0.1f}, {0.0f, 0.5f, zPos * 0.1f},
        {5.0f, 0.5f, zPos * 0.1f}
    };

    for (int i = 0; i < 11; i++)
    {
        if (players[i] && players[i]->actor)
        {
            players[i]->actor->pos = startPos[i];
            players[i]->actor->vel = {0, 0, 0};
        }
    }
}

void Team::SelectPlayerByMouse(const Camera3D &cam)
{
    if (isAI) return;

    Vector2 mouse = GetMousePosition();
    float closestDist = 999999;
    int closestIndex = -1;

    for (int i = 0; i < 11; i++)
    {
        Vector2 screenPos = GetWorldToScreen(players[i]->actor->pos, cam);
        float dist = Vector2Distance(screenPos, mouse);
        if (dist < 30.0f && dist < closestDist)
        {
            closestDist = dist;
            closestIndex = i;
        }
    }

    if (closestIndex >= 0)
        selectedIndex = closestIndex;
}

void Team::Update(float dt, Camera3D &cam)
{
    for (int i = 0; i < 11; i++)
    {
        if (isAI)
        {
            if (aiControllers[i])
                aiControllers[i]->Update(players[i], dt);
        }
        else if (i == selectedIndex)
        {
            if (activeController)
                activeController->Update(players[selectedIndex], dt);
            UpdateThirdPersonCamera(cam, players[selectedIndex]);
        }
    }
}

const Player* Team::GetSelectedPlayer() const
{
    if (isAI || selectedIndex < 0 || selectedIndex >= 11)
        return nullptr;
    return players[selectedIndex];
}

void Team::DrawSelection(const Camera3D &cam) const
{
    if (isAI) return;
    Vector3 pos = players[selectedIndex]->actor->pos;
    float radius = players[selectedIndex]->actor->radius;
    DrawCircle3D(pos, radius + 0.1f, {0, 1, 0}, 360, WHITE);
}

