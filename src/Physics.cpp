#include "Physics.h"

void PhysicsWorld::Step(float dt)
{
    // Integrate bodies
    for (auto *b : bodies)
    {
        if (b->isStatic)
            continue;

        // Apply gravity
        b->vel.y += gravity * dt;

        // Integrate position
        b->pos = Vector3Add(b->pos, Vector3Scale(b->vel, dt));

        // Collisions with planes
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

                // Ground friction
                b->vel.x *= friction;
                b->vel.z *= friction;
            }
        }
    }

    // Sphere–sphere collisions
    for (size_t i = 0; i < bodies.size(); i++)
    {
        for (size_t j = i + 1; j < bodies.size(); j++)
        {
            RigidBody *a = bodies[i];
            RigidBody *b = bodies[j];
            if (a->isStatic && b->isStatic)
                continue;

            Vector3 delta = Vector3Subtract(b->pos, a->pos);
            float dist = Vector3Length(delta);
            float minDist = a->radius + b->radius;

            if (dist < minDist && dist > 0.0f)
            {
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
                if (relVel < 0)
                {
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

void PhysicsWorld::Draw() const
{
    for (auto &pl : planes)
        DrawPlane(Vector3Scale(pl.normal, -pl.offset), {50, 50}, pl.color);

    for (auto *b : bodies)
        DrawSphere(b->pos, b->radius, b->color);
}