#include "RaycastEngine.hpp"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr float kDegToRad = 3.14159265359f / 180.0f;
}

namespace PHX
{
    CMP::RaycastHit RaycastEngine::Cast(const CMP::RaycastRequest &request, const std::vector<RaycastBodyView> &bodies) const
    {
        CMP::RaycastHit closestHit;
        closestHit.hit = false;
        closestHit.distance = request.maxDistance;

        Vector3D direction = request.direction;
        const float dirMag = static_cast<float>(
            std::sqrt(direction.x_ * direction.x_ + direction.y_ * direction.y_ + direction.z_ * direction.z_));
        if (dirMag > 0.001f)
        {
            direction.x_ /= dirMag;
            direction.y_ /= dirMag;
            direction.z_ /= dirMag;
        }

        for (const RaycastBodyView &entry : bodies)
        {
            if (entry.body == nullptr || entry.collider == nullptr || !entry.collider->canCollide)
            {
                continue;
            }

            if (entry.entityId == request.ignoreEntityId)
            {
                continue;
            }

            const float halfWidthX = entry.collider->collisionRadiusX;
            const float halfDepthZ = entry.collider->collisionRadiusZ;

            const float rad = entry.body->rotation * kDegToRad;
            const float cosR = static_cast<float>(std::cos(rad));
            const float sinR = static_cast<float>(std::sin(rad));
            const float rightX = cosR;
            const float rightZ = -sinR;
            const float forwardX = sinR;
            const float forwardZ = cosR;

            const float centerX = entry.body->position.x_ + entry.collider->colliderOffset.x_ * rightX + entry.collider->colliderOffset.z_ * forwardX;
            const float centerZ = entry.body->position.z_ + entry.collider->colliderOffset.x_ * rightZ + entry.collider->colliderOffset.z_ * forwardZ;
            const float centerY = entry.body->position.y_ + entry.collider->colliderOffset.y_;

            const float minX = centerX - halfWidthX;
            const float maxX = centerX + halfWidthX;
            const float minZ = centerZ - halfDepthZ;
            const float maxZ = centerZ + halfDepthZ;

            float tMin = 0.0f;
            float tMax = request.maxDistance;

            if (direction.x_ != 0.0f)
            {
                float t1 = (minX - request.origin.x_) / direction.x_;
                float t2 = (maxX - request.origin.x_) / direction.x_;
                if (t1 > t2)
                {
                    std::swap(t1, t2);
                }
                tMin = std::max(tMin, t1);
                tMax = std::min(tMax, t2);
            }
            else if (request.origin.x_ < minX || request.origin.x_ > maxX)
            {
                continue;
            }

            if (direction.z_ != 0.0f)
            {
                float t1 = (minZ - request.origin.z_) / direction.z_;
                float t2 = (maxZ - request.origin.z_) / direction.z_;
                if (t1 > t2)
                {
                    std::swap(t1, t2);
                }
                tMin = std::max(tMin, t1);
                tMax = std::min(tMax, t2);
            }
            else if (request.origin.z_ < minZ || request.origin.z_ > maxZ)
            {
                continue;
            }

            if (tMin <= tMax && tMin >= 0.0f && tMin <= request.maxDistance && tMin < closestHit.distance)
            {
                closestHit.hit = true;
                closestHit.distance = tMin;
                closestHit.hitPoint.x_ = request.origin.x_ + direction.x_ * tMin;
                closestHit.hitPoint.y_ = request.origin.y_ + direction.y_ * tMin;
                closestHit.hitPoint.z_ = request.origin.z_ + direction.z_ * tMin;
                closestHit.targetEntityId = entry.entityId;

                Vector3D diff = {closestHit.hitPoint.x_ - centerX, closestHit.hitPoint.y_ - centerY, closestHit.hitPoint.z_ - centerZ};
                const float diffMag = static_cast<float>(std::sqrt(diff.x_ * diff.x_ + diff.z_ * diff.z_));
                if (diffMag > 0.001f)
                {
                    closestHit.normal.x_ = diff.x_ / diffMag;
                    closestHit.normal.y_ = 0.0f;
                    closestHit.normal.z_ = diff.z_ / diffMag;
                }
            }
        }

        if (request.checkTerrain && direction.y_ < 0.0f && request.origin.y_ > 0.0f)
        {
            const float t = -request.origin.y_ / direction.y_;
            if (t >= 0.0f && t <= request.maxDistance && t < closestHit.distance)
            {
                closestHit.hit = true;
                closestHit.distance = t;
                closestHit.hitPoint = {request.origin.x_ + direction.x_ * t, 0.0f, request.origin.z_ + direction.z_ * t};
                closestHit.normal = {0.0f, 1.0f, 0.0f};
                closestHit.targetEntityId = -1;
            }
        }

        if (closestHit.hit)
        {
            if (request.calculateReflection)
            {
                const float dotProduct = direction.x_ * closestHit.normal.x_ + direction.y_ * closestHit.normal.y_ +
                                         direction.z_ * closestHit.normal.z_;

                closestHit.reflectedDir.x_ = direction.x_ - 2.0f * dotProduct * closestHit.normal.x_;
                closestHit.reflectedDir.y_ = direction.y_ - 2.0f * dotProduct * closestHit.normal.y_;
                closestHit.reflectedDir.z_ = direction.z_ - 2.0f * dotProduct * closestHit.normal.z_;

                const float reflMag = static_cast<float>(
                    std::sqrt(closestHit.reflectedDir.x_ * closestHit.reflectedDir.x_ +
                              closestHit.reflectedDir.y_ * closestHit.reflectedDir.y_ +
                              closestHit.reflectedDir.z_ * closestHit.reflectedDir.z_));
                if (reflMag > 0.001f)
                {
                    closestHit.reflectedDir.x_ /= reflMag;
                    closestHit.reflectedDir.y_ /= reflMag;
                    closestHit.reflectedDir.z_ /= reflMag;
                }
            }

            if (request.calculateRefraction)
            {
                const float n1 = 1.0f;
                const float n2 = 1.5f;
                const float n = n1 / n2;
                const float dotProduct = direction.x_ * closestHit.normal.x_ + direction.y_ * closestHit.normal.y_ +
                                         direction.z_ * closestHit.normal.z_;
                const float discriminant = 1.0f - n * n * (1.0f - dotProduct * dotProduct);

                if (discriminant >= 0.0f)
                {
                    const float sqrtDisc = static_cast<float>(std::sqrt(discriminant));
                    closestHit.refractedDir.x_ = n * direction.x_ + (n * dotProduct - sqrtDisc) * closestHit.normal.x_;
                    closestHit.refractedDir.y_ = n * direction.y_ + (n * dotProduct - sqrtDisc) * closestHit.normal.y_;
                    closestHit.refractedDir.z_ = n * direction.z_ + (n * dotProduct - sqrtDisc) * closestHit.normal.z_;
                }
            }
        }

        return closestHit;
    }
}
