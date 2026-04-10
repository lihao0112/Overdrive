#include "CollisionEngine.hpp"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr float kDegToRad = 3.14159265359f / 180.0f;
}

namespace PHX
{
    namespace
    {
        void TriggerWallDeflection(CMP::physic &dynamicBody, float fallbackDirX, float fallbackDirZ)
        {
            const float vx = dynamicBody.speed.x_;
            const float vz = dynamicBody.speed.z_;
            const float horizontalSpeed = std::sqrt(vx * vx + vz * vz);

            if (horizontalSpeed < 2.0f)
            {
                return;
            }

            const float fallbackLen = std::sqrt(fallbackDirX * fallbackDirX + fallbackDirZ * fallbackDirZ);
            if (fallbackLen < 0.0001f)
            {
                return;
            }

            const float nx = fallbackDirX / fallbackLen;
            const float nz = fallbackDirZ / fallbackLen;

            const float headingRadians = dynamicBody.rotation * kDegToRad;
            const float forwardX = std::sin(headingRadians);
            const float forwardZ = std::cos(headingRadians);
            const float rightX = forwardZ;
            const float rightZ = -forwardX;

            float deflectX = rightX;
            float deflectZ = rightZ;
            if ((nx * rightX + nz * rightZ) < 0.0f)
            {
                deflectX = -rightX;
                deflectZ = -rightZ;
            }

            const float deflectLen = std::sqrt(deflectX * deflectX + deflectZ * deflectZ);
            if (deflectLen < 0.0001f)
            {
                deflectX = nx;
                deflectZ = nz;
            }
            else
            {
                deflectX /= deflectLen;
                deflectZ /= deflectLen;
            }

            const float impactTowardsWall = std::max(0.0f, -(vx * nx + vz * nz));
            const float impactIntensity = std::max(horizontalSpeed * 0.25f, impactTowardsWall);
            const float duration = std::clamp(impactIntensity * 0.010f, 0.06f, 0.22f);
            const float speed = std::clamp(impactIntensity * 0.45f, 1.5f, 8.0f);

            if (dynamicBody.wallDeflectTimer > 0.0f && dynamicBody.wallDeflectSpeed >= speed)
            {
                return;
            }

            dynamicBody.wallDeflectDir = {deflectX, 0.0f, deflectZ};
            dynamicBody.wallDeflectDuration = duration;
            dynamicBody.wallDeflectTimer = duration;
            dynamicBody.wallDeflectSpeed = speed;
            dynamicBody.nitroActive = false;
            dynamicBody.nitroJustActivated = false;
            dynamicBody.drifting = false;
        }
    }

    bool CollisionEngine::TestCollision(const CollisionBodyView &a, const CollisionBodyView &b) const
    {
        float dummyNormalX = 0.0f;
        float dummyNormalZ = 0.0f;
        float dummyOverlap = 0.0f;
        return CheckOverlapOBB(a, b, dummyNormalX, dummyNormalZ, dummyOverlap);
    }

    void CollisionEngine::Step(const std::vector<CollisionBodyView> &bodies) const
    {
        for (size_t i = 0; i < bodies.size(); ++i)
        {
            for (size_t j = i + 1; j < bodies.size(); ++j)
            {
                if (bodies[i].body == nullptr || bodies[i].collider == nullptr ||
                    bodies[j].body == nullptr || bodies[j].collider == nullptr)
                {
                    continue;
                }

                float normalX = 0.0f;
                float normalZ = 0.0f;
                float overlap = 0.0f;

                if (!CheckOverlapOBB(bodies[i], bodies[j], normalX, normalZ, overlap))
                {
                    continue;
                }

                if (bodies[i].collider->isStatic && bodies[j].collider->isStatic)
                {
                    continue;
                }

                CollisionBodyView mutableA = bodies[i];
                CollisionBodyView mutableB = bodies[j];
                ResolvePenetration(mutableA, mutableB, normalX, normalZ, overlap);
            }
        }
    }

    bool CollisionEngine::CheckOverlapOBB(const CollisionBodyView &a, const CollisionBodyView &b,
                                          float &normalX, float &normalZ, float &overlap) const
    {
        const float radA = a.body->rotation * kDegToRad;
        const float radB = b.body->rotation * kDegToRad;

        const float forwardAx = static_cast<float>(std::sin(radA));
        const float forwardAz = static_cast<float>(std::cos(radA));
        const float rightAx = forwardAz;
        const float rightAz = -forwardAx;

        const float forwardBx = static_cast<float>(std::sin(radB));
        const float forwardBz = static_cast<float>(std::cos(radB));
        const float rightBx = forwardBz;
        const float rightBz = -forwardBx;

        const float centerAx = a.body->position.x_ + a.collider->colliderOffset.x_ * rightAx + a.collider->colliderOffset.z_ * forwardAx;
        const float centerAz = a.body->position.z_ + a.collider->colliderOffset.x_ * rightAz + a.collider->colliderOffset.z_ * forwardAz;
        const float centerBx = b.body->position.x_ + b.collider->colliderOffset.x_ * rightBx + b.collider->colliderOffset.z_ * forwardBx;
        const float centerBz = b.body->position.z_ + b.collider->colliderOffset.x_ * rightBz + b.collider->colliderOffset.z_ * forwardBz;

        const float dx = centerBx - centerAx;
        const float dz = centerBz - centerAz;
        const float distSq = dx * dx + dz * dz;

        const float radiusA = static_cast<float>(
            std::sqrt(a.collider->collisionRadiusX * a.collider->collisionRadiusX +
                      a.collider->collisionRadiusZ * a.collider->collisionRadiusZ));
        const float radiusB = static_cast<float>(
            std::sqrt(b.collider->collisionRadiusX * b.collider->collisionRadiusX +
                      b.collider->collisionRadiusZ * b.collider->collisionRadiusZ));
        const float radiusSum = radiusA + radiusB;

        if (distSq >= (radiusSum * radiusSum))
        {
            return false;
        }

        const float proj1A = a.collider->collisionRadiusX;
        const float proj1B = std::abs(b.collider->collisionRadiusX * (rightAx * rightBx + rightAz * rightBz)) +
                             std::abs(b.collider->collisionRadiusZ * (rightAx * forwardBx + rightAz * forwardBz));
        const float dist1 = std::abs(dx * rightAx + dz * rightAz);
        if (dist1 > proj1A + proj1B)
        {
            return false;
        }

        const float proj2A = a.collider->collisionRadiusZ;
        const float proj2B = std::abs(b.collider->collisionRadiusX * (forwardAx * rightBx + forwardAz * rightBz)) +
                             std::abs(b.collider->collisionRadiusZ * (forwardAx * forwardBx + forwardAz * forwardBz));
        const float dist2 = std::abs(dx * forwardAx + dz * forwardAz);
        if (dist2 > proj2A + proj2B)
        {
            return false;
        }

        const float proj3A = std::abs(a.collider->collisionRadiusX * (rightBx * rightAx + rightBz * rightAz)) +
                             std::abs(a.collider->collisionRadiusZ * (rightBx * forwardAx + rightBz * forwardAz));
        const float proj3B = b.collider->collisionRadiusX;
        const float dist3 = std::abs(dx * rightBx + dz * rightBz);
        if (dist3 > proj3A + proj3B)
        {
            return false;
        }

        const float proj4A = std::abs(a.collider->collisionRadiusX * (forwardBx * rightAx + forwardBz * rightAz)) +
                             std::abs(a.collider->collisionRadiusZ * (forwardBx * forwardAx + forwardBz * forwardAz));
        const float proj4B = b.collider->collisionRadiusZ;
        const float dist4 = std::abs(dx * forwardBx + dz * forwardBz);
        if (dist4 > proj4A + proj4B)
        {
            return false;
        }

        float dist = static_cast<float>(std::sqrt(distSq));
        if (dist < 0.001f)
        {
            dist = 0.001f;
        }

        normalX = dx / dist;
        normalZ = dz / dist;
        overlap = radiusSum - dist;
        return true;
    }

    void CollisionEngine::ResolvePenetration(CollisionBodyView &a, CollisionBodyView &b, float normalX, float normalZ, float overlap) const
    {
        if (a.collider->isStatic && !b.collider->isStatic)
        {
            TriggerWallDeflection(*b.body, normalX, normalZ);
            b.body->position.x_ += normalX * overlap;
            b.body->position.z_ += normalZ * overlap;
            return;
        }

        if (!a.collider->isStatic && b.collider->isStatic)
        {
            TriggerWallDeflection(*a.body, -normalX, -normalZ);
            a.body->position.x_ -= normalX * overlap;
            a.body->position.z_ -= normalZ * overlap;
            return;
        }

        const float separation = overlap * 0.5f;
        a.body->position.x_ -= normalX * separation;
        a.body->position.z_ -= normalZ * separation;
        b.body->position.x_ += normalX * separation;
        b.body->position.z_ += normalZ * separation;
    }
}
