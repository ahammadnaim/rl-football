#pragma once

#include "raylib.h"
#include "raymath.h"
#include <vector>

class RigidBody {
public:
    Vector3 pos;
    Vector3 vel;
    float radius;
    float mass;
    bool isStatic;
    Color color;

    RigidBody(Vector3 position = {0, 0, 0}, float r = 0.5f, float m = 1.0f,
              bool stat = false, Color c = WHITE)
        : pos(position), vel({0, 0, 0}), radius(r), mass(m),
          isStatic(stat), color(c) {}
};

class Plane {
public:
    Vector3 normal;
    float offset;
    Color color;

    Plane(Vector3 n = {0, 1, 0}, float o = 0.0f, Color c = GREEN)
        : normal(Vector3Normalize(n)), offset(o), color(c) {}
};

class PhysicsWorld {
private:
    float gravity = -9.8f;
    float restitution = 0.5f; // bounce
    float friction = 0.95f;   // ground friction

    std::vector<RigidBody*> bodies;
    std::vector<Plane> planes;

public:
    PhysicsWorld(float g = -9.8f, float e = 0.5f, float f = 0.95f)
        : gravity(g), restitution(e), friction(f) {}

    void AddBody(RigidBody* body) { bodies.push_back(body); }

    void AddPlane(Vector3 normal, float offset, Color color = GREEN) {
        planes.emplace_back(normal, offset, color);
    }

    void Step(float dt);
    void Draw() const;
};
