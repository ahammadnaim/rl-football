#include "controller.h"


// --- Global variable definitions ---
Vector3 goalLeftCenter{0, 1.5f, -10};
Vector3 goalRightCenter{0, 1.5f, 10};
float goalWidth = 3.0f;
float goalHeight = 2.5f;
const float fieldHalfWidth = 8.0f;
const float fieldHalfLength = 12.0f;
const Color wallColor = BLANK;

AIController::AIController(RigidBody *b, Player *players[11])
{
    ball = b;
    for (int i = 0; i < 11; ++i)
        teamPlayers[i] = players[i];
}

float AIController::randf(float a, float b) { return a + (float)rand() / RAND_MAX * (b - a); }
float AIController::length(const Vector3 &v) { return Vector3Length(v); }
Vector3 AIController::normalize(const Vector3 &v) { return (length(v) > 1e-6f) ? Vector3Normalize(v) : Vector3{0,0,0}; }
float AIController::dist(const Vector3 &a, const Vector3 &b) { return length(Vector3Subtract(a,b)); }

std::vector<Player*> AIController::getTeammates(Player *self)
{
    std::vector<Player*> mates;
    for (int i = 0; i < 11; ++i)
    {
        Player *p = teamPlayers[i];
        if (p && p != self)
            mates.push_back(p);
    }
    return mates;
}

Vector3 AIController::roleOffset(Position pos, bool attacking)
{
        switch (pos)
        {
            case GK: return Vector3{0.0f, 0.0f, (attacking ? -6.0f : -10.0f) * formationSpacing}; // keep near goal
            case DEF: return Vector3{(rand()%2? -1.0f:1.0f) * 2.0f * formationSpacing, 0.0f, (attacking ? -4.0f : -8.0f) * formationSpacing};
            case MID: return Vector3{(rand()%3 - 1) * 1.5f * formationSpacing, 0.0f, (attacking ? 0.0f : -2.0f) * formationSpacing};
            case FW:  return Vector3{(rand()%3 - 1) * 1.0f * formationSpacing, 0.0f, (attacking ? 6.0f : 3.0f) * formationSpacing};
            default:  return Vector3{0,0,0};
        }
}

float AIController::opennessScore(Player *self, Player *candidate)
{
    if (!self || !candidate || !candidate->actor) return -1.0f;
    float d = dist(candidate->actor->pos, ball->pos);
    float c = dist(self->actor->pos, candidate->actor->pos);
    float forwardBias = -candidate->actor->pos.z;
    return (1.0f / (1.0f + d)) * 0.6f + (c > 1.5f ? 0.4f : 0.0f) + (forwardBias * 1e-3f);
}

Player *AIController::choosePassTarget(Player *self, std::vector<Player*> mates)
{
    Player *best = nullptr; float bestScore = -1e9f;
    for (Player *t : mates)
    {
        if (!t || !t->actor) continue;
        float score = opennessScore(self, t);
        if (score > bestScore) { bestScore = score; best = t; }
    }
    return best;
}

// --- AIController Update ---
void AIController::Update(Player *player, float dt)
{
    if (!ball || !player || !player->actor) return;

        // Basic values
        Vector3 myPos = player->actor->pos;
        Vector3 ballPos = ball->pos;
        float dToBall = dist(myPos, ballPos);

        // teammates (may be empty if not available)
        std::vector<Player*> teammates = getTeammates(player);

        // Determine opponent goal (reuse your logic)
        Vector3 opponentGoal = (ball->pos.z < 0.0f) ? goalRightCenter : goalLeftCenter;

        // --- ROLE + SITUATION AWARENESS ---
        Position pos = player->getPosition();
        bool ballIsNear = (dToBall < pressRange);
        bool attacking = (ball->pos.z < 0.0f ? ball->pos.z > myPos.z : ball->pos.z < myPos.z); // heuristic: ball more forward than me?
        // compute target position: either support/formation or ball-intercept
        Vector3 formationBase = ballPos; // use ball as anchor for dynamic formation
        Vector3 desired = formationBase; // will override below

        // prefer formation position relative to ball (dynamic)
        Vector3 offset = roleOffset(pos, attacking);
        desired = Vector3Add(formationBase, offset);
        desired.y = myPos.y; // same height

        // Keepers have special box constraints
        if (pos == GK)
        {
            // keeper stays near own goal region (clamp x/z)
            Vector3 ownGoal = (ball->pos.z < 0.0f) ? goalLeftCenter : goalRightCenter;
            // place keeper between ball and goal but inside box
            Vector3 toBall = Vector3Subtract(ballPos, ownGoal);
            Vector3 keeperSpot = Vector3Add(ownGoal, Vector3Scale(normalize(toBall), 3.0f)); // 3 units ahead of goal
            desired = keeperSpot;
            // If ball is dangerously close, come out slightly
            if (dToBall < 8.0f) desired = Vector3Add(desired, Vector3Scale(normalize(Vector3Subtract(ballPos, desired)), 2.0f));
        }

        // If ball is very close and we're closest teammate, try to take control / dribble / pass / shoot
        bool iAmClosestToBall = true;
        if (!teammates.empty())
        {
            for (auto &t : teammates)
            {
                if (!t || !t->actor || t == player) continue;
                if (dist(t->actor->pos, ballPos) < dToBall - 0.1f) { iAmClosestToBall = false; break; }
            }
        }

        // If ball is in range to intercept or I'm the closest, attempt to take control
        if (dToBall < interceptRange && iAmClosestToBall)
        {
            // Move to ball
            Vector3 toBall = Vector3Subtract(ballPos, myPos);
            toBall.y = 0;
            Vector3 dir = normalize(toBall);

            // If very close, control the ball
            if (dToBall < 1.0f)
            {
                // Decision: shoot, dribble or pass depending on role and outlook
                // If forward and clear shot at goal, take it
                float distBallToGoal = dist(ballPos, opponentGoal);
                if ((pos == FW || pos == MID) && distBallToGoal < 20.0f && dist(myPos, opponentGoal) < 18.0f)
                {
                    // Shoot towards opponent goal
                    Vector3 shotDir = normalize(Vector3Subtract(opponentGoal, ballPos));
                    shotDir.y = 0.0f;
                    if (length(shotDir) > 0.001f)
                    {
                        float shootPower = (pos == FW) ? 14.0f : 10.0f;
                        ball->vel = Vector3Scale(shotDir, shootPower);
                        // give a little recoil movement to player
                        player->actor->vel = Vector3Scale(shotDir, 2.0f);
                    }
                    return;
                }

                // Otherwise try to pass to an open teammate
                if (!teammates.empty())
                {
                    Player *target = choosePassTarget(player, teammates);
                    if (target && target->actor)
                    {
                        // kick the ball toward the target (simple pass)
                        Vector3 passDir = normalize(Vector3Subtract(target->actor->pos, ballPos));
                        if (length(passDir) > 0.001f)
                        {
                            ball->vel = Vector3Scale(passDir, passSpeed);
                            // after pass, move to a support location (push forward for attackers, hold for defenders)
                            if (pos == MID || pos == FW)
                            {
                                // push forward to be an option
                                desired = Vector3Add(target->actor->pos, Vector3Scale(normalize(Vector3Subtract(opponentGoal, target->actor->pos)), 3.0f));
                            }
                            else
                            {
                                // fall back to formation
                                desired = Vector3Add(ballPos, roleOffset(pos, false));
                            }
                            // small delay isn't necessary here; Update will set vel next frame
                            return;
                        }
                    }
                }

                // If no good pass or team unavailable, dribble toward space (toward opponent goal)
                Vector3 forward = normalize(Vector3Subtract(opponentGoal, myPos));
                player->actor->vel = Vector3Scale(forward, dribbleSpeed);
                return;
            }
            else
            {
                // Move fast to intercept or contain ball
                float maxSpeed = 4.0f;
                if (pos == GK) maxSpeed = 3.0f;
                if (pos == DEF) maxSpeed = 4.0f;
                if (pos == MID) maxSpeed = 4.5f;
                if (pos == FW)  maxSpeed = 5.0f;

                player->actor->vel = Vector3Scale(dir, maxSpeed);
                return;
            }
        }

        // --- PRESSING and SUPPORT ---
        if (ballIsNear && !iAmClosestToBall)
        {
            // If ball near but not mine: press if forward or midfielder, otherwise hold position
            if (pos == FW || pos == MID)
            {
                // move toward ball but keep some spacing
                Vector3 toBall = Vector3Subtract(ballPos, myPos);
                toBall.y = 0;
                Vector3 dir = normalize(toBall);
                float speed = (pos == FW) ? 5.0f : 4.5f;
                player->actor->vel = Vector3Scale(dir, speed);
                return;
            }
            else
            {
                // defenders try to hold backline / maintain formation
                desired = Vector3Add(ballPos, roleOffset(pos, false));
            }
        }

        // --- FORMATION / SUPPORT MOVEMENT ---
        // If not directly involved, move toward the desired formation/support spot
        Vector3 toTarget = Vector3Subtract(desired, myPos);
        toTarget.y = 0;
        float d = length(toTarget);

        // some randomness to avoid robots stacking exactly same coords
        if (d < 0.8f)
        {
            // small jitter to maintain motion and avoid collisions
            player->actor->vel = { 0, player->actor->vel.y, 0 };
        }
        else
        {
            Vector3 dir = normalize(toTarget);
            float maxSpeed = 4.0f;
            switch (pos)
            {
                case GK: maxSpeed = 3.0f; break;
                case DEF: maxSpeed = 4.0f; break;
                case MID: maxSpeed = 4.5f; break;
                case FW: maxSpeed = 5.0f; break;
                default: maxSpeed = 4.0f; break;
            }

            // If desired is far forward and we are a forward, push faster
            if ((pos == FW || pos == MID) && attacking) maxSpeed += 0.5f;

            player->actor->vel = Vector3Scale(dir, maxSpeed);
        }

        // small safety cap (optional)
        if (length(player->actor->vel) > 6.0f)
            player->actor->vel = Vector3Scale(normalize(player->actor->vel), 6.0f);
}
