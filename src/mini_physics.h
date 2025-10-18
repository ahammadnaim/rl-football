#pragma once

#include "raylib.h"
#include "raymath.h"
#include <vector>
#include <algorithm>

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

    void AddBody(RigidBody* body) {bodies.push_back(body);}

    void removeBody(RigidBody* body) {
        bodies.erase(std::remove(bodies.begin(), bodies.end(), body), bodies.end());
    }

    void AddPlane(Vector3 normal, float offset, Color color = GREEN) {
        planes.emplace_back(normal, offset, color);
    }

    void Step(float dt) {
        // Integrate bodies
        for (auto* b : bodies) {
            if (b->isStatic) continue;

            // Apply gravity
            b->vel.y += gravity * dt;

            // Integrate position
            b->pos = Vector3Add(b->pos, Vector3Scale(b->vel, dt));

            // Collisions with planes
            for (auto& pl : planes) {
                float dist = Vector3DotProduct(pl.normal, b->pos) + pl.offset;
                if (dist < b->radius) {
                    // Push out
                    b->pos = Vector3Add(b->pos, Vector3Scale(pl.normal, b->radius - dist));

                    // Reflect velocity
                    float vn = Vector3DotProduct(b->vel, pl.normal);
                    if (vn < 0)
                        b->vel = Vector3Subtract(b->vel, Vector3Scale(pl.normal, (1.0f + restitution) * vn));

                    // Ground friction
                    b->vel.x *= friction;
                    b->vel.z *= friction;
                }
            }
        }

        // Sphere–sphere collisions
        for (size_t i = 0; i < bodies.size(); i++) {
            for (size_t j = i + 1; j < bodies.size(); j++) {
                RigidBody* a = bodies[i];
                RigidBody* b = bodies[j];
                if (a->isStatic && b->isStatic) continue;

                Vector3 delta = Vector3Subtract(b->pos, a->pos);
                float dist = Vector3Length(delta);
                float minDist = a->radius + b->radius;

                if (dist < minDist && dist > 0.0f) {
                    Vector3 n = Vector3Scale(delta, 1.0f / dist);
                    float overlap = minDist - dist;

                    // Separate bodies
                    if (!a->isStatic)
                        a->pos = Vector3Subtract(a->pos, Vector3Scale(n, overlap * 0.5f));
                    if (!b->isStatic)
                        b->pos = Vector3Add(b->pos, Vector3Scale(n, overlap * 0.5f));

                    // Normal velocity component
                    float vA = Vector3DotProduct(a->vel, n);
                    float vB = Vector3DotProduct(b->vel, n);
                    float relVel = vB - vA;

                    // Impulse
                    if (relVel < 0) {
                        float e = restitution;
                        float jImpulse = -(1 + e) * relVel / (1 / a->mass + 1 / b->mass);

                        Vector3 impulse = Vector3Scale(n, jImpulse);
                        if (!a->isStatic)
                            a->vel = Vector3Subtract(a->vel, Vector3Scale(impulse, 1 / a->mass));
                        if (!b->isStatic)
                            b->vel = Vector3Add(b->vel, Vector3Scale(impulse, 1 / b->mass));
                    }
                }
            }
        }
    }

    void Draw() const {
        for (auto& pl : planes)
            DrawPlane(Vector3Scale(pl.normal, -pl.offset), {50, 50}, pl.color);

        for (auto* b : bodies)
            DrawSphere(b->pos, b->radius, b->color);
    }
};
