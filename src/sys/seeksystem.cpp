#include "seeksystem.hpp"

#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"

#include "../utils/utils.hpp"

#include "../Types/Vector3D.hpp"

#include <algorithm>
#include <cmath>

namespace
{
    float clampf(float value, float minValue, float maxValue)
    {
        return std::max(minValue, std::min(value, maxValue));
    }
}

namespace SYS
{
    void SeekSystem::update(EntityManager &entityManager)
    {
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponentPair<CMP::seek, CMP::physic>())
                {
                    CMP::physic &phy = *entityManager.physics_comp.Get(&en);
                    CMP::seek &seek = *entityManager.seek_comp.Get(&en);
                    CMP::collision_avoidance *avoidCmp =
                        en.HasComponent<CMP::collision_avoidance>() ? entityManager.collision_avoidance_comp.Get(&en) : nullptr;

                    Vector3D toTarget = seek.seekPosition - phy.position;
                    toTarget.y_ = 0.f;
                    float distance = toTarget.magnitud();



                    if (distance <= Math::MATH_EPSILON)
                    {
                        phy.moveForce = 0.f;
                        phy.brake = true;
                        phy.currentTurn *= (1.f - phy.turnInertia);

                        if (!avoidCmp || avoidCmp->distance == 0.f)
                        {
                            phy.rotationDelta = phy.currentTurn;
                        }
                        return;
                    }

                    float scalar;
                    Vector3D vectorial;

                    utilities::utils::calculate_direction(phy.position, seek.seekPosition, phy.rotation, vectorial, scalar);

                    float rotRad = phy.rotation * Math::MATH_PI / 180.0f;
                    Vector3D forward = {
                        static_cast<float>(std::sin(rotRad)),
                        0.f,
                        static_cast<float>(std::cos(rotRad))
                    };

                    float alignment = clampf(scalar / distance, -1.f, 1.f);
                    float targetTurn = clampf(vectorial.y_ * 2.5f, -1.f, 1.f);
                    float turnDemand = std::fabs(targetTurn);

                    if (alignment < -0.15f)
                    {
                        targetTurn = (vectorial.y_ >= 0.f) ? 1.f : -1.f;
                    }

                    float turnBlend = clampf(phy.turnInertia * 1.25f, 0.08f, 0.55f);
                    phy.currentTurn = phy.currentTurn * (1.f - turnBlend) + targetTurn * turnBlend;

                    float forwardSpeed = Vector3D::dot(phy.speed, forward);
                    float desiredSpeed = phy.maxSpeed * (0.55f + 0.45f * std::max(alignment, 0.f));
                    desiredSpeed *= clampf(1.f - std::fabs(phy.currentTurn) * 0.30f, 0.60f, 1.f);
                    desiredSpeed *= clampf(1.f - turnDemand * 0.20f, 0.70f, 1.f);

                    // Si hay coche detectado por delante pero aún lejos, priorizar alcanzarlo.
                    if (avoidCmp)
                    {
                        CMP::collision_avoidance &avoid = *avoidCmp;
                        float catchupBias = clampf(avoid.catchupBias, 0.75f, 1.35f);
                        if (avoid.distance > 0.f)
                        {
                            Vector3D toTraffic = avoid.avoid_position - phy.position;
                            toTraffic.y_ = 0.f;
                            float trafficAhead = Vector3D::dot(forward, toTraffic);
                            if (trafficAhead > 0.f)
                            {
                                float closeRange = avoid.colide_distance * 0.55f;
                                float farRange = avoid.colide_distance * 1.8f;
                                float distanceNorm = 0.f;
                                if (farRange > closeRange)
                                {
                                    distanceNorm = clampf((avoid.distance - closeRange) / (farRange - closeRange), 0.f, 1.f);
                                }

                                float catchupBoost = phy.maxSpeed * (0.15f + 0.20f * distanceNorm) * catchupBias;
                                desiredSpeed = std::min(desiredSpeed + catchupBoost, phy.maxSpeed);
                            }
                        }
                    }

                    // En recta y con buena alineación, permitir algo más de empuje.
                    if (distance > 22.f && alignment > 0.92f && turnDemand < 0.25f)
                    {
                        desiredSpeed = std::min(desiredSpeed + phy.maxSpeed * 0.12f, phy.maxSpeed);
                    }

                    const float slowRadius = 12.f;
                    if (distance < slowRadius)
                    {
                        desiredSpeed *= clampf(distance / slowRadius, 0.25f, 1.f);
                    }

                    desiredSpeed = clampf(desiredSpeed, 5.5f, phy.maxSpeed * 1.0f);

                    float moveForce = 0.f;
                    bool shouldBrake = false;

                    if (alignment < -0.25f)
                    {
                        shouldBrake = forwardSpeed > 1.5f;
                        moveForce = shouldBrake ? 0.f : -10.f;
                    }
                    else
                    {
                        float speedError = desiredSpeed - forwardSpeed;
                        moveForce = clampf(speedError * 2.8f, -12.f, 42.f);

                        if ((std::fabs(phy.currentTurn) > 0.82f && forwardSpeed > desiredSpeed + 1.8f) ||
                            (distance < 6.f && forwardSpeed > desiredSpeed))
                        {
                            shouldBrake = true;
                            if (moveForce > 0.f)
                            {
                                moveForce = 0.f;
                            }
                        }
                    }

                    phy.moveForce = moveForce;
                    phy.brake = shouldBrake;

                    if (!avoidCmp || avoidCmp->distance == 0.f)
                    {
                        phy.rotationDelta = phy.currentTurn;
                    }

                }
            });
    }
} // namespace SYS