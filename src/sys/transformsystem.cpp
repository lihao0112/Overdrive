#include "transformsystem.hpp"
#include "../ECS/EntityManager.hpp"
#include "../cmp/physic.hpp"
#include "../cmp/render.hpp"
#include "../cmp/transform.hpp"
#include "../fachada/arbol_de_escena/arbol_de_escena.hpp"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <glm/gtc/matrix_transform.hpp>

// Helper functions
namespace
{
    constexpr float DEG2RAD_CONST = 0.017453292519943295f;

    float lerp(float a, float b, float t) { return a + (b - a) * t; }

    float nowSeconds()
    {
        using clock = std::chrono::steady_clock;
        auto now = clock::now().time_since_epoch();
        return std::chrono::duration_cast<std::chrono::duration<float>>(now).count();
    }

    float randomRange(float min, float max)
    {
        float unit = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
        return min + (max - min) * unit;
    }

    glm::mat4 buildModelMatrixFromEuler(const Vector3D &position, float yawDeg, float pitchDeg, float rollDeg, const Vector3D &scale)
    {
        glm::mat4 model(1.0f);
        model = glm::translate(model, glm::vec3(position.x_, position.y_, position.z_));
        // Assumes Y-up: yaw around Y, pitch around X, roll around Z (forward axis)
        model = glm::rotate(model, glm::radians(yawDeg), glm::vec3(0.f, 1.f, 0.f));
        model = glm::rotate(model, glm::radians(pitchDeg), glm::vec3(1.f, 0.f, 0.f));
        model = glm::rotate(model, glm::radians(rollDeg), glm::vec3(0.f, 0.f, 1.f));
        model = glm::scale(model, glm::vec3(scale.x_, scale.y_, scale.z_));
        return model;
    }

    glm::mat4 buildModelMatrixAxisAngle(const Vector3D &position, const Vector3D &axis, float angleDeg, const Vector3D &scale)
    {
        glm::mat4 model(1.0f);
        model = glm::translate(model, glm::vec3(position.x_, position.y_, position.z_));

        glm::vec3 axisVec{axis.x_, axis.y_, axis.z_};
        const float axisLen = glm::length(axisVec);
        if (axisLen > 0.0001f && angleDeg != 0.0f)
        {
            axisVec /= axisLen;
            model = glm::rotate(model, glm::radians(angleDeg), axisVec);
        }

        model = glm::scale(model, glm::vec3(scale.x_, scale.y_, scale.z_));
        return model;
    }
} // namespace

namespace SYS
{
    void TransformSystem::update(EntityManager &entityManager, float deltaTime)
    {
        if (deltaTime <= 0.f)
            return;

        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                applyDriftEffects(en, entityManager, deltaTime);
                applyNitroEffects(en, entityManager, deltaTime);
                //applySuspensionEffects(en, entityManager, deltaTime);
                applyShakeEffects(en, entityManager, deltaTime);
                updateVisualTransforms(en, entityManager, deltaTime);
            });

        syncSceneGraphFromRender(entityManager);
    }

    void TransformSystem::pullFromScene(EntityManager &entityManager)
    {
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (!en.HasComponent<CMP::transform>())
                    return;
                CMP::transform *transform = entityManager.transform_comp.Get(&en);
                if (!transform)
                    return;
                transform->pullFromNode();
            });
    }

    void TransformSystem::pushToScene(EntityManager &entityManager)
    {
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (!en.HasComponent<CMP::transform>())
                    return;
                CMP::transform *transform = entityManager.transform_comp.Get(&en);
                if (!transform)
                    return;
                transform->pushToNode();
            });
    }

    void TransformSystem::setSceneRoot(NM::Node *root) { sceneRoot_ = root; }

    void TransformSystem::syncSceneGraphFromRender(EntityManager &entityManager)
    {
        if (!sceneRoot_)
        {
            return;
        }

        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (!en.HasComponent<CMP::render>())
                {
                    if (en.HasComponent<CMP::transform>())
                    {
                        CMP::transform *transform = entityManager.transform_comp.Get(&en);
                        if (transform && transform->nodo)
                        {
                            NM::Node *node = transform->nodo;
                            if (node->getFather())
                            {
                                node->getFather()->removeSon(node);
                            }
                            transform->nodo = nullptr;
                        }
                    }
                    return;
                }

                CMP::render *render = entityManager.render_comp.Get(&en);
                if (!render || !render->model)
                {
                    if (en.HasComponent<CMP::transform>())
                    {
                        CMP::transform *transform = entityManager.transform_comp.Get(&en);
                        if (transform && transform->nodo)
                        {
                            NM::Node *node = transform->nodo;
                            if (node->getFather())
                            {
                                node->getFather()->removeSon(node);
                            }
                            transform->nodo = nullptr;
                        }
                    }
                    return;
                }

                CMP::transform *transform = nullptr;
                if (en.HasComponent<CMP::transform>())
                {
                    transform = entityManager.transform_comp.Get(&en);
                }
                else
                {
                    entityManager.transform_comp.Add(&en, CMP::transform{});
                    transform = entityManager.transform_comp.Get(&en);
                }

                if (!transform)
                {
                    return;
                }

                if (!transform->nodo)
                {
                    auto node = std::make_unique<NM::Node>(render->model);
                    NM::Node *rawNode = node.get();
                    sceneRoot_->addSon(node);
                    transform->nodo = rawNode;
                }

                if (transform->nodo)
                {
                    glm::mat4 modelMatrix(1.0f);
                    if (en.HasComponent<CMP::physic>())
                    {
                        const float rollDeg = transform->rollAngle + transform->driftTilt;
                        const float pitchDeg = transform->pitchAngle;
                        const float yawDeg = transform->visualRotation;
                        modelMatrix = buildModelMatrixFromEuler(render->position, yawDeg, pitchDeg, rollDeg, render->scale);
                    }
                    else
                    {
                        modelMatrix =
                            buildModelMatrixAxisAngle(render->position, render->axis_of_rotation, render->rotation, render->scale);
                    }
                    transform->nodo->set_Local_Transformation_Matrix(modelMatrix);
                }
            });
    }

    void TransformSystem::applyDriftEffects(Entity &en, EntityManager &entityManager, float deltaTime)
    {

        if (en.HasComponentPair<CMP::physic, CMP::transform>())
        {
            CMP::physic *physic = entityManager.physics_comp.Get(&en);
            CMP::transform *transform = entityManager.transform_comp.Get(&en);

            if (!physic || !transform)
                return;

            float targetDriftTilt = 0.f;
            float targetRoll = 0.f;

            if (physic->drifting && physic->driftTimer > 0.f)
            {
                targetDriftTilt = 8.f * (physic->driftAngle > 0.f ? 1.f : -1.f);
                targetRoll = 5.f * (physic->driftAngle > 0.f ? 1.f : -1.f);

                float driftIntensity = std::min(physic->driftTimer / 2.f, 1.f);
                targetDriftTilt *= driftIntensity;
                targetRoll *= driftIntensity;
            }

            float driftSpeedMultiplier = 4.0f;
            transform->setTargetRoll(targetRoll, driftSpeedMultiplier);
            transform->driftTilt = lerp(transform->driftTilt, targetDriftTilt, deltaTime * 6.0f);
        }
    }

    void TransformSystem::applyNitroEffects(Entity &en, EntityManager &entityManager, float deltaTime)
    {
        if (en.HasComponentPair<CMP::physic, CMP::transform>())
        {
            CMP::physic *physic = entityManager.physics_comp.Get(&en);
            CMP::transform *transform = entityManager.transform_comp.Get(&en);

            if (!physic || !transform)
                return;

            if (physic->nitroActive && physic->nitroAmount > 0.f)
            {
                transform->nitroShake = lerp(transform->nitroShake, 0.1f, deltaTime * 5.f);

                if (physic->nitroJustActivated)
                {
                    transform->impactShake = 0.15f;
                    physic->nitroJustActivated = false;
                }
            }
            else
            {
                transform->nitroShake = lerp(transform->nitroShake, 0.f, deltaTime * 3.f);
            }

            if (transform->impactShake > 0.f)
            {
                transform->impactShake = lerp(transform->impactShake, 0.f, deltaTime * 4.f);
            }
        }
    }

    void TransformSystem::applySuspensionEffects(Entity &en, EntityManager &entityManager, float deltaTime)
    {
        if (en.HasComponentPair<CMP::physic, CMP::transform>())
        {
            CMP::physic *physic = entityManager.physics_comp.Get(&en);
            CMP::transform *transform = entityManager.transform_comp.Get(&en);

            if (!physic || !transform)
                return;

            float speed = sqrtf(physic->speed.x_ * physic->speed.x_ + physic->speed.z_ * physic->speed.z_) / 2;

            if (speed < 0.1f)
            {
                return;
            }

            float targetPitch = 0.f;
            if (speed > 5.f)
            {
                targetPitch = -3.f * (speed / physic->maxSpeed);
            }

            if (physic->brake)
            {
                targetPitch = 5.f;
            }

            if (physic->jumping)
            {
                targetPitch = 10.f;
            }

            float pitchSpeedMultiplier = 1.5f;
            transform->setTargetPitch(targetPitch, pitchSpeedMultiplier);

            float suspensionFrequency = 1.0f;
            float suspensionAmplitude = 0.003f * speed;
            suspensionAmplitude = std::min(suspensionAmplitude, 0.05f);
            transform->suspensionOffset = sinf(nowSeconds() * suspensionFrequency) * suspensionAmplitude;
        }
    }

    void TransformSystem::applyShakeEffects(Entity &en, EntityManager &entityManager, float deltaTime)
    {
        if (en.HasComponent<CMP::transform>())
        {
            CMP::transform *transform = entityManager.transform_comp.Get(&en);

            if (!transform)
                return;

            if (transform->shakeTimer > 0.f)
            {
                transform->shakeTimer -= deltaTime;
            }

            float totalShake = transform->nitroShake + transform->impactShake;
            if (totalShake > 0.f && transform->shakeTimer <= 0.f)
            {
                transform->shakeTimer = 0.05f;

                float shakeX = randomRange(-1.0f, 1.0f) * totalShake;
                float shakeY = randomRange(-1.0f, 1.0f) * totalShake;
                float shakeZ = randomRange(-1.0f, 1.0f) * totalShake;

                transform->visualPosition.x_ += shakeX;
                transform->visualPosition.y_ += shakeY;
                transform->visualPosition.z_ += shakeZ;
            }
        }
    }

    void TransformSystem::updateVisualTransforms(Entity &en, EntityManager &entityManager, float deltaTime)
    {
        if (en.HasComponent<CMP::physic>() && en.HasComponent<CMP::transform>() && en.HasComponent<CMP::render>())
        {
            CMP::physic *physic = entityManager.physics_comp.Get(&en);
            CMP::transform *transform = entityManager.transform_comp.Get(&en);
            CMP::render *render = entityManager.render_comp.Get(&en);

            if (!physic || !transform || !render)
                return;

            float turnInput = physic->currentTurn;
            float speed = sqrtf(physic->speed.x_ * physic->speed.x_ + physic->speed.z_ * physic->speed.z_);

            float targetRollFromTurn = 0.f;
            if (speed > 2.f && fabsf(turnInput) > 0.1f)
            {
                float turnIntensity = fabsf(turnInput) * (speed / physic->maxSpeed);
                targetRollFromTurn = -25.f * turnIntensity * (turnInput > 0.f ? 1.f : -1.f);
            }

            float bankingSpeedMultiplier = 2.5f;
            transform->setTargetRoll(targetRollFromTurn, bankingSpeedMultiplier);

            transform->rollAngle = lerp(transform->rollAngle, transform->targetRoll * -0.2f, deltaTime * transform->rollSpeed);
            transform->pitchAngle = lerp(transform->pitchAngle, transform->targetPitch, deltaTime * transform->pitchSpeed);

            float totalRotation = transform->rollAngle + transform->driftTilt;
            transform->visualAxis = {sinf(DEG2RAD_CONST * totalRotation), cosf(DEG2RAD_CONST * totalRotation), 0.f};

            transform->visualRotation = lerp(transform->visualRotation, physic->rotation, deltaTime / transform->rotationSmoothness);

            float verticalOffset = transform->suspensionOffset;
            transform->visualPosition.x_ = physic->position.x_;
            transform->visualPosition.y_ = physic->position.y_ + verticalOffset;
            transform->visualPosition.z_ = physic->position.z_;

            float finalRotation = transform->visualRotation;
            Vector3D finalAxis = {transform->visualAxis.x_, 1.f, transform->visualAxis.z_};

            if (en.HasComponent<CMP::render>())
            {
                render->position = transform->visualPosition;
                render->rotation = finalRotation;
                render->axis_of_rotation = finalAxis;

                float scaleMod = 1.f + (transform->pitchAngle * 0.01f);
                render->scale = {scaleMod, scaleMod, scaleMod};
            }
        }
    }
} // namespace SYS
