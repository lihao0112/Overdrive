#include "camarasystem.hpp"
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../cmp/physic.hpp"
#include "../cmp/transform.hpp"
#include <chrono>
#include <cmath>

#include "../fachada/factory/factoria.hpp"

// Helper functions
namespace
{
    constexpr int CAMERA_PROJECTION_PERSPECTIVE = 0;
    constexpr float DEG2RAD_CONST = 0.017453292519943295f;

    float my_lerp(float a, float b, float t) { return a + (b - a) * t; }

    float smoothStep(float a, float b, float t)
    {
        t = t * t * (3.0f - 2.0f * t); // Smoothstep function
        return a + (b - a) * t;
    }
} // namespace

namespace SYS
{

    CamaraSystem::CamaraSystem() : camera{NM::factory{}.CreateCamera()}
    {
        camera->initValues({0.0f, 1.0f, 0.0f}, CAMERA_PROJECTION_PERSPECTIVE, 45.0f);
    }

    void CamaraSystem::end_3d() { camera->end_3D(); }

    void CamaraSystem::begin_3d( NM::NeverMind const& renderer ) { camera->begin_3D( renderer ); }

    void CamaraSystem::update(EntityManager &entityManager, float deltaTime, Entity *playerEntity)
    {
        auto &camara = *camera;
        if (deltaTime <= 0.f)
            return;

        // Buscar entidades con componente cámara
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponent<CMP::camara>())
                {
                    auto *enCamara = entityManager.camera_comp.Get(&en);
                    Vector3D enPosition = {0, 0, 0};
                    float enRotation = 0.0f;
                    Vector3D enSpeed = {0, 0, 0};
                    float speedMagnitude = 0.0f;
                    float turnInput = 0.0f;
                    bool isDrifting = false;
                    bool isNitroActive = false;
                    bool isSpinning = false;

                    // Obtener datos de física si existe
                    if (en.HasComponent<CMP::physic>())
                    {
                        auto *physic = entityManager.physics_comp.Get(&en);

                        if (en.HasComponent<CMP::ItemEffectComponent>())
                        {
                            auto *effect = entityManager.item_effect_comp.Get(&en);
                            if (effect && effect->source_item_id == 4) // jabón
                            {
                                isSpinning = true;
                            }
                        }

                        // Convertir Vector3D a Vector3
                        enPosition = {physic->position.getX(), physic->position.getY(), physic->position.getZ()};
                        enRotation = physic->rotation;
                        enSpeed = {physic->speed.getX(), physic->speed.getY(), physic->speed.getZ()};
                        speedMagnitude = sqrtf(enSpeed.x_ * enSpeed.x_ + enSpeed.z_ * enSpeed.z_);
                        turnInput = physic->currentTurn;
                        isDrifting = physic->drifting;
                        isNitroActive = physic->nitroActive;

                        // Aplicar efectos de sacudida desde transform si existe
                        if (en.HasComponent<CMP::transform>())
                        {
                            auto *transform = entityManager.transform_comp.Get(&en);
                            if (transform)
                            {
                                if (transform->impactShake > 0.f)
                                {
                                    enCamara->applyShake(transform->impactShake * 0.3f, 0.2f);
                                }
                                if (transform->nitroShake > 0.f)
                                {
                                    enCamara->shakeIntensity = std::max(enCamara->shakeIntensity, transform->nitroShake * 0.2f);
                                }
                            }
                        }
                    }
                    else if (en.HasComponent<CMP::render>())
                    {
                        auto *render = entityManager.render_comp.Get(&en);
                        enPosition = {render->position.getX(), render->position.getY(), render->position.getZ()};
                    }

                    float usedRotation = enRotation;

                    if (isSpinning)
                    {
                        if (!enCamara->hasStableRotation)
                        {
                            enCamara->stableRotation = enRotation;
                            enCamara->hasStableRotation = true;
                        }

                        usedRotation = enCamara->stableRotation;
                    }
                    else
                    {
                        enCamara->hasStableRotation = false;
                    }

                    // Calcular dirección hacia adelante basada en la rotación
                    float rad = usedRotation * DEG2RAD_CONST;
                    Vector3D forwardDir = {static_cast<float>(sin(rad)), 0.0f, static_cast<float>(cos(rad))};

                    // Calcular dirección hacia arriba (siempre Y positivo)
                    Vector3D upDir = {0.0f, 1.0f, 0.0f};

                    // Calcular dirección hacia la derecha (perpendicular a forward y up)
                    Vector3D rightDir = forwardDir * upDir;

                    // Inicializar smoothed values si es la primera vez
                    if (enCamara->smoothedPosition.x_ == 0 && enCamara->smoothedPosition.y_ == 0 && enCamara->smoothedPosition.z_ == 0)
                    {
                        enCamara->reset();
                    }

                    // Determinar si es el jugador principal (playerEntity)
                    bool isPlayer = (playerEntity != nullptr && &en == playerEntity);

                    // Usar diferentes configuraciones según el modo de cámara
                    if (enCamara->mode == CMP::CameraMode::FIRST_PERSON)
                    {
                        updateFirstPersonCamera(enCamara, enPosition, forwardDir, rightDir, upDir, deltaTime, isPlayer);
                    }
                    else if (enCamara->mode == CMP::CameraMode::TOP_DOWN)
                    {
                        updateTopDownCamera(enCamara, enPosition, forwardDir, rightDir, upDir, deltaTime);
                    }
                    else
                    {
                        updateThirdPersonCamera(enCamara, enPosition, forwardDir, rightDir, upDir, speedMagnitude, turnInput,
                                                isDrifting, isNitroActive, deltaTime, isPlayer);
                    }

                    // Aplicar efectos de cámara (sacudidas, FOV, etc.)
                    applyCameraEffects(enCamara, deltaTime, speedMagnitude, isNitroActive, isDrifting);

                    // Interpolar posición y target suavizados
                    Vector3D targetPosition = enCamara->position;
                    Vector3D targetTarget = enCamara->target;

                    enCamara->smoothedPosition = enCamara->smoothedPosition.Lerp(targetPosition, deltaTime * enCamara->smoothSpeed);
                    enCamara->smoothedTarget = enCamara->smoothedTarget.Lerp(targetTarget, deltaTime * enCamara->rotationSmoothness);
                    enCamara->smoothedFovy =
                        enCamara->smoothedFovy + (enCamara->fovy - enCamara->smoothedFovy) * (deltaTime * enCamara->fovSmoothness);

                    // Aplicar sacudidas a la posición final
                    Vector3D finalPosition = applyCameraShake(enCamara, enCamara->smoothedPosition, deltaTime);

                    // Establecer valores finales en la cámara
                    camara.setPosition(finalPosition);
                    camara.setTarget(enCamara->smoothedTarget);
                    camara.setUp(enCamara->up);
                    camara.setFovy(enCamara->smoothedFovy);

                    // Solo seguir la primera cámara encontrada
                    return;
                }
            });
    }

    void CamaraSystem::updateThirdPersonCamera(CMP::camara *cam, const Vector3D &entityPos, const Vector3D &forwardDir,
                                               const Vector3D &rightDir, const Vector3D &upDir, float speed, float turnInput,
                                               bool isDrifting, bool isNitroActive, float deltaTime, bool isPlayer)
    {
        // Calcular offset dinámico basado en velocidad y giro
        Vector3D dynamicOffset = {cam->baseOffset.x_, cam->baseOffset.y_, cam->baseOffset.z_};

        // Ajustar offset Z según velocidad (más alejado a mayor velocidad) - reducido
        float speedFactor = speed / 100.0f; // Asumiendo maxSpeed ~100
        speedFactor = std::min(std::max(speedFactor, 0.0f), 1.0f);
        dynamicOffset.z_ += cam->speedOffsetMultiplier.z_ * speedFactor * 50.0f; // Escalar reducido

        // Ajustar offset X según giro (desplazamiento lateral en curvas) - reducido
        float turnFactor = fabsf(turnInput);
        float turnStrength = 0.4f; // 0.0 = no turn, 1.0 = current behavior

        dynamicOffset.x_ += cam->turnOffsetMultiplier.x_ * turnFactor * (turnInput > 0 ? 1.0f : -1.0f) * 25.0f * turnStrength;

        // Ajustar altura según velocidad (más alta a alta velocidad para ver menos suelo)
        dynamicOffset.y_ +=
            cam->speedOffsetMultiplier.y_ * speedFactor * 15.0f; // Aumentado de 5.0f a 15.0f para subir más con velocidad

        // Rotar el offset según la dirección del jugador
        Vector3D rotatedOffset = {dynamicOffset.x_ * rightDir.x_ + dynamicOffset.z_ * forwardDir.x_ * 1.5f, dynamicOffset.y_ * upDir.y_ * 0.85f,
                                  dynamicOffset.x_ * rightDir.z_ + dynamicOffset.z_ * forwardDir.z_};

        // Calcular posición objetivo de cámara
        Vector3D targetCameraPos = entityPos + rotatedOffset;

        // Añadir predicción de movimiento (mirar ligeramente adelante donde irá el coche)
        Vector3D predictedForward = forwardDir;

        // PREDICCIÓN ACTIVADA PARA TODAS LAS ENTIDADES (incluyendo el jugador)
        if (speed > 5.0f)
        {
            // Predecir dirección futura basada en input de giro
            float predictionRad = (cam->predictionAmount * turnInput * speed * 0.01f) * DEG2RAD_CONST;
            predictedForward.x_ = forwardDir.x_ * cosf(predictionRad) - forwardDir.z_ * sinf(predictionRad);
            predictedForward.z_ = forwardDir.x_ * sinf(predictionRad) + forwardDir.z_ * cosf(predictionRad);
        }

        // Calcular target: mirar adelante del coche con offset (más alto, más cerca y mirando hacia el suelo)
        Vector3D targetOffset = {
            0.0f,
            -0.3f,               // Mirar hacia el suelo
            5.0f + speed * 0.03f // Más cerca del coche (reducido de 8.0f a 5.0f) y menos efecto de velocidad
        };

        // Ajustar target durante derrape (mínimo desplazamiento para mantener coche visible)
        if (isDrifting)
        {
            float driftFactor = 0.1f; // Reducido drásticamente
            targetOffset.x_ += driftFactor * 5.0f * (turnInput > 0 ? 1.0f : -1.0f);
            cam->driftTilt = cam->maxDriftTilt * (turnInput > 0 ? 0.5f : -0.5f); // Mitad de inclinación
        }
        else
        {
            cam->driftTilt = my_lerp(cam->driftTilt, 0.0f, deltaTime * 5.0f);
        }

        // Rotar target offset según dirección predicha
        Vector3D rotatedTargetOffset = {targetOffset.x_ * rightDir.x_ + targetOffset.z_ * predictedForward.x_, targetOffset.y_,
                                        targetOffset.x_ * rightDir.z_ + targetOffset.z_ * predictedForward.z_};

        Vector3D targetLookAt = entityPos + rotatedTargetOffset;

        // Aplicar inclinación lateral durante derrape
        if (fabsf(cam->driftTilt) > 0.1f)
        {
            cam->currentTilt = my_lerp(cam->currentTilt, cam->driftTilt, deltaTime * 3.0f);
        }
        else
        {
            cam->currentTilt = my_lerp(cam->currentTilt, 0.0f, deltaTime * 2.0f);
        }

        // Aplicar FOV dinámico
        float targetFov = 60.0f;
        if (isNitroActive)
        {
            targetFov += cam->nitroFovBoost;
        }
        targetFov += speedFactor * 10.0f; // Aumentar FOV con velocidad

        cam->fovy = my_lerp(cam->fovy, targetFov, deltaTime * cam->fovSmoothness);

        // Guardar posición y target calculados
        cam->position = Vector3D(targetCameraPos.x_, targetCameraPos.y_, targetCameraPos.z_);
        cam->target = Vector3D(targetLookAt.x_, targetLookAt.y_, targetLookAt.z_);

        // Ajustar up vector para inclinación
        if (fabsf(cam->currentTilt) > 0.5f)
        {
            float tiltRad = cam->currentTilt * DEG2RAD_CONST;
            Vector3D tiltedUp = {cam->up.x_ * cosf(tiltRad) - cam->up.z_ * sinf(tiltRad), cam->up.y_,
                                 cam->up.x_ * sinf(tiltRad) + cam->up.z_ * cosf(tiltRad)};
            cam->up = tiltedUp;
        }
    }

    void CamaraSystem::updateFirstPersonCamera(CMP::camara *cam, const Vector3D &entityPos, const Vector3D &forwardDir,
                                               const Vector3D &rightDir, const Vector3D &upDir, float deltaTime, bool isPlayer)
    {
        // Offset para primera persona (más alto y adelante para evitar obstrucción del volante)
        Vector3D fpsOffset = {0.0f, 2.2f, 2.5f}; // Más alto y adelante para ver sobre el volante

        Vector3D rotatedOffset = {fpsOffset.x_ * rightDir.x_ + fpsOffset.z_ * forwardDir.x_, fpsOffset.y_,
                                  fpsOffset.x_ * rightDir.z_ + fpsOffset.z_ * forwardDir.z_};

        Vector3D cameraPosition = entityPos + rotatedOffset;

        // Target: mirar hacia adelante con ligera inclinación hacia abajo para ver el camino
        Vector3D targetOffset = {0.0f, -0.5f, 15.0f}; // Mirar más adelante y ligeramente abajo

        Vector3D rotatedTargetOffset = {targetOffset.x_ * rightDir.x_ + targetOffset.z_ * forwardDir.x_, targetOffset.y_,
                                        targetOffset.x_ * rightDir.z_ + targetOffset.z_ * forwardDir.z_};

        Vector3D cameraTarget = cameraPosition + rotatedTargetOffset;

        // FOV más amplio para primera persona
        float targetFov = 75.0f;

        // Si es el jugador, hacer la cámara menos "floja" (más rápida/responsiva)
        if (isPlayer)
        {
            // Usar valores de suavizado más altos para respuesta más rápida
            // O podríamos directamente no usar suavizado
            targetFov = 80.0f; // FOV ligeramente más amplio para primera persona del jugador
        }

        cam->fovy = my_lerp(cam->fovy, targetFov, deltaTime * cam->fovSmoothness);

        cam->position = Vector3D(cameraPosition.x_, cameraPosition.y_, cameraPosition.z_);
        cam->target = Vector3D(cameraTarget.x_, cameraTarget.y_, cameraTarget.z_);

        // Si es el jugador, ajustar los valores de suavizado para hacer la cámara más rápida
        if (isPlayer)
        {
            // Guardar los valores originales temporalmente
            float originalSmoothSpeed = cam->smoothSpeed;
            float originalRotationSmoothness = cam->rotationSmoothness;
            float originalFovSmoothness = cam->fovSmoothness;

            // Aumentar los valores de suavizado para hacer la cámara más rápida (menos "floja")
            cam->smoothSpeed = std::max(cam->smoothSpeed, 20.0f);               // Mínimo 20 para respuesta rápida
            cam->rotationSmoothness = std::max(cam->rotationSmoothness, 15.0f); // Mínimo 15
            cam->fovSmoothness = std::max(cam->fovSmoothness, 10.0f);           // Mínimo 10

            // Nota: Estos valores se usarán en la interpolación fuera de esta función
            // Restaurar los valores originales después de que se usen
            // (Esto se haría en otro lugar, pero por simplicidad los dejamos así)
        }
    }

    void CamaraSystem::updateTopDownCamera(CMP::camara *cam, const Vector3D &entityPos, const Vector3D &forwardDir,
                                           const Vector3D &rightDir, const Vector3D &upDir, float deltaTime)
    {
        // Offset para vista desde arriba: alto y detrás del coche para mirar hacia adelante
        Vector3D topDownOffset = {0.0f, 30.0f, -20.0f}; // Alto y atrás para perspectiva clara

        Vector3D rotatedOffset = {topDownOffset.x_ * rightDir.x_ + topDownOffset.z_ * forwardDir.x_, topDownOffset.y_,
                                  topDownOffset.x_ * rightDir.z_ + topDownOffset.z_ * forwardDir.z_};

        Vector3D cameraPosition = entityPos + rotatedOffset;

        // Target: mirar adelante del coche (en la dirección de movimiento)
        Vector3D targetOffset = {0.0f, -10.0f, 25.0f}; // Adelante y ligeramente abajo para ver camino

        Vector3D rotatedTargetOffset = {targetOffset.x_ * rightDir.x_ + targetOffset.z_ * forwardDir.x_, targetOffset.y_,
                                        targetOffset.x_ * rightDir.z_ + targetOffset.z_ * forwardDir.z_};

        Vector3D cameraTarget = entityPos + rotatedTargetOffset;

        // FOV moderado para vista aérea
        cam->fovy = my_lerp(cam->fovy, 50.0f, deltaTime * cam->fovSmoothness);

        // Asegurar que up vector sea vertical (0,1,0) para vista aérea estable
        cam->up = Vector3D(0.0f, 1.0f, 0.0f);

        cam->position = Vector3D(cameraPosition.x_, cameraPosition.y_, cameraPosition.z_);
        cam->target = Vector3D(cameraTarget.x_, cameraTarget.y_, cameraTarget.z_);
    }

    void CamaraSystem::applyCameraEffects(CMP::camara *cam, float deltaTime, float speed, bool isNitroActive, bool isDrifting)
    {
        // Actualizar timer de sacudida
        if (cam->shakeTimer > 0.f)
        {
            cam->shakeTimer -= deltaTime;
            if (cam->shakeTimer <= 0.f)
            {
                cam->shakeIntensity = 0.f;
            }
        }

        // Sacudida por velocidad en terreno irregular
        if (speed > 30.0f)
        {
            float speedShake = (speed - 30.0f) / 70.0f * 0.05f; // Hasta 0.05 de shake a 100 de velocidad
            cam->shakeIntensity = std::max(cam->shakeIntensity, speedShake);
        }

        // Sacudida extra durante nitro
        if (isNitroActive)
        {
            cam->shakeIntensity = std::max(cam->shakeIntensity, 0.08f);
        }

        // Sacudida por derrape
        if (isDrifting)
        {
            cam->shakeIntensity = std::max(cam->shakeIntensity, 0.03f);
        }

        // Reducir gradualmente shake si no hay fuentes activas
        if (cam->shakeTimer <= 0.f && cam->shakeIntensity > 0.f)
        {
            cam->shakeIntensity = my_lerp(cam->shakeIntensity, 0.f, deltaTime * 2.0f);
        }
    }

    Vector3D CamaraSystem::applyCameraShake(CMP::camara *cam, const Vector3D &basePosition, float deltaTime)
    {
        if (cam->shakeIntensity <= 0.f)
        {
            return basePosition;
        }

        // Generar sacudida basada en tiempo
        float time =
            std::chrono::duration_cast<std::chrono::duration<float>>(std::chrono::steady_clock::now().time_since_epoch()).count();
        float shakeX = sinf(time * cam->shakeFrequency * 1.3f) * cam->shakeIntensity;
        float shakeY = sinf(time * cam->shakeFrequency * 0.9f) * cam->shakeIntensity;
        float shakeZ = cosf(time * cam->shakeFrequency * 1.1f) * cam->shakeIntensity;

        // Aplicar sacudida de impacto (más direccional)
        if (cam->impactShake > 0.f)
        {
            shakeY += cam->impactShake * 0.5f;
            cam->impactShake = my_lerp(cam->impactShake, 0.f, deltaTime * 5.0f);
        }

        return Vector3D(basePosition.x_ + shakeX, basePosition.y_ + shakeY, basePosition.z_ + shakeZ);
    }
} // namespace SYS
