#pragma once
#include "controller.h"
#include "player.h"

class AIController : public Controller
{
public:
    RigidBody *ball;

    AIController(RigidBody *b) : ball(b) {}

    // Note: Update signature now accepts goal posts (left/right centers and size).
    // If you need to keep the original Controller::Update override, adjust base class accordingly.
    void Update(Player *player, float dt, const Vector3 &goalLeftCenter, const Vector3 &goalRightCenter, float goalWidth, float goalHeight)
    {
        if (!ball || !player)
            return;

        // Helper lambdas
        auto randf = [](float a, float b) { return a + (float)rand() / RAND_MAX * (b - a); };
        auto dist = [](const Vector3 &a, const Vector3 &b) { return Vector3Length(Vector3Subtract(a, b)); };

        // Role-based preferred target relative to ball and player
        Vector3 toBall = Vector3Subtract(ball->pos, player->pos); // from player to ball
        Vector3 dirToBall = Vector3Length(toBall) > 0.0001f ? Vector3Normalize(toBall) : Vector3{0, 0, 0};

        Vector3 prefTarget = ball->pos;
        switch (player->getPosition())
        {
        case GK:
            // GK: keep a defensive offset behind the ball relative to player's current side
            prefTarget = Vector3Add(ball->pos, Vector3Scale(dirToBall, -10.0f)); // sit ~10 units behind ball
            break;
        case DEF:
            // DEF: position between ball and own goal (slightly behind the ball)
            prefTarget = Vector3Add(ball->pos, Vector3Scale(dirToBall, -6.0f));
            break;
        case MID:
            // MID: stay around the ball but keep some space to build up play
            prefTarget = Vector3Add(ball->pos, Vector3Scale(dirToBall, -3.0f));
            break;
        case FW:
            // FW: get in front of the ball towards opponent area (push forward)
            prefTarget = Vector3Add(ball->pos, Vector3Scale(dirToBall, 6.0f));
            break;
        default:
            prefTarget = ball->pos;
            break;
        }
        prefTarget.y = player->pos.y; // remain on same height level

        // Determine opponent goal based on ball position (common heuristic)
        Vector3 opponentGoal = (ball->pos.z < 0.0f) ? goalRightCenter : goalLeftCenter;

        // ABC algorithm parameters (kept small for per-frame responsiveness)
        const int SN = 6;              // number of food sources (employed bees)
        const int MAX_ITERS = 6;       // internal optimization iterations
        const int LIMIT = 4;           // trial limit to become scout

        // Arrays for sources
        Vector3 foods[SN];
        int trial[SN] = {0};
        float fitness[SN];

        // Fitness function: lower objective better -> higher fitness = 1/(1+obj)
        auto objective = [&](const Vector3 &candidate) {
            // Components:
            // - distance to role-preferred target (want small)
            // - distance to ball (role dependent)
            // - movement cost from current pos (prefer closer moves)
            float dPref = dist(candidate, prefTarget);
            float dBall = dist(candidate, ball->pos);
            float dMove = dist(candidate, player->pos);

            // Role-weighting
            float wPref = 1.0f, wBall = 1.0f, wMove = 0.5f;
            if (player->getPosition() == GK) { wPref = 1.5f; wBall = 0.5f; wMove = 0.2f; }
            if (player->getPosition() == DEF) { wPref = 1.2f; wBall = 0.8f; wMove = 0.4f; }
            if (player->getPosition() == MID) { wPref = 1.0f; wBall = 1.0f; wMove = 0.6f; }
            if (player->getPosition() == FW) { wPref = 0.8f; wBall = 1.4f; wMove = 0.7f; }

            // Small bonus for candidates that move roughly toward opponent goal when attacking
            float goalBonus = 0.0f;
            if (player->getPosition() == FW || player->getPosition() == MID)
            {
                float dToGoal = dist(candidate, opponentGoal);
                goalBonus = (1.0f / (1.0f + dToGoal)) * 0.5f; // smaller distance => larger bonus
            }

            return wPref * dPref + wBall * dBall * 0.5f + wMove * dMove * 0.2f - goalBonus;
        };

        auto calcFitness = [&](float obj) {
            return 1.0f / (1.0f + obj);
        };

        // Initialize food sources around preferred target with small random offsets
        for (int i = 0; i < SN; ++i)
        {
            foods[i] = Vector3{
                prefTarget.x + randf(-4.0f, 4.0f),
                prefTarget.y,
                prefTarget.z + randf(-4.0f, 4.0f)};
            float obj = objective(foods[i]);
            fitness[i] = calcFitness(obj);
            trial[i] = 0;
        }

        // Main ABC loop (lightweight)
        for (int iter = 0; iter < MAX_ITERS; ++iter)
        {
            // Employed bees: exploit by modifying each food source
            for (int i = 0; i < SN; ++i)
            {
                int k = rand() % SN;
                while (k == i) k = rand() % SN;

                // generate a neighbor by perturbing along difference with another source
                Vector3 phi = Vector3Subtract(foods[i], foods[k]);
                float alpha = randf(-1.0f, 1.0f);
                Vector3 candidate = Vector3Add(foods[i], Vector3Scale(phi, alpha));

                // small random jitter towards preferred target
                candidate.x += randf(-1.0f, 1.0f);
                candidate.z += randf(-1.0f, 1.0f);
                candidate.y = foods[i].y;

                float objCand = objective(candidate);
                float fitCand = calcFitness(objCand);
                if (fitCand > fitness[i])
                {
                    foods[i] = candidate;
                    fitness[i] = fitCand;
                    trial[i] = 0;
                }
                else
                {
                    ++trial[i];
                }
            }

            // Onlooker bees: probabilistically choose good sources and try to improve
            // compute sum fitness
            float sumFit = 0.0f;
            for (int i = 0; i < SN; ++i) sumFit += fitness[i];

            int onlookers = SN; // keep number comparable
            for (int o = 0; o < onlookers; ++o)
            {
                float r = randf(0.0f, sumFit);
                float acc = 0.0f;
                int sel = 0;
                for (; sel < SN; ++sel)
                {
                    acc += fitness[sel];
                    if (acc >= r) break;
                }
                if (sel >= SN) sel = SN - 1;

                // try neighbor around selected
                int k = rand() % SN;
                while (k == sel) k = rand() % SN;
                Vector3 phi = Vector3Subtract(foods[sel], foods[k]);
                float alpha = randf(-1.0f, 1.0f);
                Vector3 candidate = Vector3Add(foods[sel], Vector3Scale(phi, alpha));
                candidate.x += randf(-1.0f, 1.0f);
                candidate.z += randf(-1.0f, 1.0f);
                candidate.y = foods[sel].y;

                float objCand = objective(candidate);
                float fitCand = calcFitness(objCand);
                if (fitCand > fitness[sel])
                {
                    foods[sel] = candidate;
                    fitness[sel] = fitCand;
                    trial[sel] = 0;
                }
                else
                {
                    ++trial[sel];
                }
            }

            // Scout phase: abandon sources that haven't improved
            for (int i = 0; i < SN; ++i)
            {
                if (trial[i] > LIMIT)
                {
                    // generate a new random source near preferred target
                    foods[i] = Vector3{
                        prefTarget.x + randf(-6.0f, 6.0f),
                        prefTarget.y,
                        prefTarget.z + randf(-6.0f, 6.0f)};
                    float obj = objective(foods[i]);
                    fitness[i] = calcFitness(obj);
                    trial[i] = 0;
                }
            }
        }

        // pick the best food source
        int best = 0;
        for (int i = 1; i < SN; ++i)
            if (fitness[i] > fitness[best]) best = i;

        Vector3 target = foods[best];

        // If attacker is close to ball and in reasonable position, attempt a shot towards opponent goal
        float dToBall = dist(player->pos, ball->pos);
        float dBallToGoal = dist(ball->pos, opponentGoal);
        bool inShootingRange = (dToBall < 2.0f && dBallToGoal > 1.0f);

        if ((player->getPosition() == FW || player->getPosition() == MID) && inShootingRange)
        {
            // Move onto the ball, then apply a kick impulse toward the opponent goal
            // First set player's desired velocity to approach the ball
            Vector3 toBallDir = Vector3Normalize(Vector3Subtract(ball->pos, player->pos));
            player->vel = Vector3Scale(toBallDir, 6.0f);

            // If very close, "kick" the ball towards the goal
            if (dToBall < 0.9f)
            {
                Vector3 shotDir = Vector3Subtract(opponentGoal, ball->pos);
                shotDir.y = 0.0f;
                float len = Vector3Length(shotDir);
                if (len > 0.001f)
                {
                    shotDir = Vector3Normalize(shotDir);
                    // Shoot strength scales with role
                    float shootPower = (player->getPosition() == FW) ? 14.0f : 10.0f;
                    // Apply to ball velocity (assumes ball->vel exists)
                    ball->vel = Vector3Scale(shotDir, shootPower);
                }
            }

            return; // action decided for this frame
        }

        // compute desired velocity towards target with role-based max speed
        float maxSpeed = 4.0f;
        switch (player->getPosition())
        {
        case GK: maxSpeed = 3.0f; break;
        case DEF: maxSpeed = 4.0f; break;
        case MID: maxSpeed = 4.5f; break;
        case FW: maxSpeed = 5.0f; break;
        default: maxSpeed = 4.0f; break;
        }

        Vector3 toTarget = Vector3Subtract(target, player->pos);
        toTarget.y = 0;
        float d = Vector3Length(toTarget);
        if (d > 0.2f)
        {
            Vector3 dir = Vector3Normalize(toTarget);
            player->vel = Vector3Scale(dir, maxSpeed);
        }
        else
        {
            player->vel = {0, 0, 0};
        }
    }
};

