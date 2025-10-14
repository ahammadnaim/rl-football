#ifndef MINI_PHYSICS_H
#define MINI_PHYSICS_H

#include "raylib.h"
#include "raymath.h"
#include <vector>

struct RigidBody {
    Vector3 pos;
    Vector3 vel;
    float radius;
    float mass;
    bool isStatic;
    Color color;

    RigidBody(Vector3 p = {0,0,0}, float r = 0.5f, float m = 1.0f, bool stat = false, Color c = WHITE)
    {
        pos = p; vel = {0,0,0};
        radius = r; mass = m; isStatic = stat;
        color = c;
    }
};

struct Plane {
    Vector3 normal;
    float offset;
    Color color;
};

struct PhysicsWorld {
    float gravity = -9.8f;
    float restitution = 0.5f;   // bounce factor
    float friction = 0.95f;
    std::vector<RigidBody*> bodies;
    std::vector<Plane> planes;

    void AddBody(RigidBody* b) { bodies.push_back(b); }
    void AddPlane(Vector3 normal, float offset, Color c = GREEN) {
        planes.push_back({Vector3Normalize(normal), offset, c});
    }

    void Step(float dt)
    {
        for (auto* b : bodies)
        {
            if (b->isStatic) continue;

            // Apply gravity
            b->vel.y += gravity * dt;

            // Integrate position
            b->pos = Vector3Add(b->pos, Vector3Scale(b->vel, dt));

            // Collide with planes
            for (auto &pl : planes)
            {
                float dist = Vector3DotProduct(pl.normal, b->pos) + pl.offset;
                if (dist < b->radius)
                {
                    // Push out
                    b->pos = Vector3Add(b->pos, Vector3Scale(pl.normal, b->radius - dist));

                    // Reflect velocity
                    float vn = Vector3DotProduct(b->vel, pl.normal);
                    if (vn < 0)
                        b->vel = Vector3Subtract(b->vel, Vector3Scale(pl.normal, (1.0f + restitution) * vn));

                    // Apply ground friction
                    b->vel.x *= friction;
                    b->vel.z *= friction;
                }
            }
        }

        // Sphere-sphere collisions
        for (size_t i = 0; i < bodies.size(); i++)
        for (size_t j = i+1; j < bodies.size(); j++)
        {
            RigidBody *a = bodies[i], *b = bodies[j];
            if (a->isStatic && b->isStatic) continue;

            Vector3 delta = Vector3Subtract(b->pos, a->pos);
            float dist = Vector3Length(delta);
            float minDist = a->radius + b->radius;

            if (dist < minDist && dist > 0.0f)
            {
                Vector3 n = Vector3Scale(delta, 1.0f / dist);
                float overlap = minDist - dist;

                // Separate bodies
                if (!a->isStatic) a->pos = Vector3Subtract(a->pos, Vector3Scale(n, overlap * 0.5f));
                if (!b->isStatic) b->pos = Vector3Add(b->pos, Vector3Scale(n, overlap * 0.5f));

                // Compute velocity along normal
                float vA = Vector3DotProduct(a->vel, n);
                float vB = Vector3DotProduct(b->vel, n);
                float relVel = vB - vA;

                // Impulse
                if (relVel < 0)
                {
                    float e = restitution;
                    float jImpulse = -(1 + e) * relVel / (1/a->mass + 1/b->mass);

                    Vector3 impulse = Vector3Scale(n, jImpulse);
                    if (!a->isStatic) a->vel = Vector3Subtract(a->vel, Vector3Scale(impulse, 1/a->mass));
                    if (!b->isStatic) b->vel = Vector3Add(b->vel, Vector3Scale(impulse, 1/b->mass));
                }
            }
        }
    }

    void Draw()
    {
        for (auto &pl : planes)
            DrawPlane(Vector3Scale(pl.normal, -pl.offset), {50, 50}, pl.color);

        for (auto* b : bodies)
            DrawSphere(b->pos, b->radius, b->color);
    }
};

#endif
