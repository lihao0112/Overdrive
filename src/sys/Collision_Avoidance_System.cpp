#include "Collision_Avoidance_System.hpp"

#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"

#include <cmath>
#include <iostream>

namespace
{
    float clampf(float value, float minValue, float maxValue)
    {
        return (value < minValue) ? minValue : (value > maxValue ? maxValue : value);
    }

    constexpr float kRoadHalfWidth = 5.2f;
    constexpr float kRoadMargin = 0.7f;
    constexpr float kCloseReactDistance = 11.0f;
    constexpr float kLateralDeadZone = 1.9f;
    constexpr float kFollowCenterBand = 4.6f;
    constexpr float kEdgeSoftZone = 0.65f;
    constexpr float kEdgeHardZone = 0.25f;
    constexpr float kInLaneBand = 6.0f;
}

namespace SYS {
    void Collision_Avoidance_System::update ( EntityManager& EM ) {
        EM.entities.ForEach(
            [ & ]( Entity &e ) {
                if ( e.HasComponentPair< CMP::collision_avoidance, CMP::physic >() ) {
                    
                    auto& avoid = *EM.collision_avoidance_comp.Get( &e );
                    auto& phy = *EM.physics_comp.Get( &e );
                    if (avoid.overtakeLockFrames > 0)
                    {
                        --avoid.overtakeLockFrames;
                    }
                    if (avoid.yieldFrames > 0)
                    {
                        --avoid.yieldFrames;
                    }
                    
                    float rotRad = phy.rotation * Math::MATH_PI / 180.0f;
                    Vector3D forward = {
                        static_cast<float>(std::sin(rotRad)),
                        0.f,
                        static_cast<float>(std::cos(rotRad))
                    };
                    Vector3D toTarget = avoid.avoid_position - phy.position;
                    Vector3D right = {forward.z_, 0.f, -forward.x_};

                    float lateralOffset =
                        forward.x_ * toTarget.z_ -
                        forward.z_ * toTarget.x_;

                    float forwardDistance = Vector3D::dot(forward, toTarget);
                    float ownForwardSpeed = Vector3D::dot(phy.speed, forward);
                    float targetForwardSpeed = Vector3D::dot(avoid.target_speed, forward);
                    float closingSpeed = ownForwardSpeed - targetForwardSpeed;

                    bool hasTarget = avoid.distance > 0.f;
                    bool sideOnlyTarget = avoid.targetSideOnly;
                    float aggression = clampf(avoid.aggression, 0.7f, 1.4f);
                    bool sameHeight = std::abs(phy.position.y_ - avoid.avoid_position.y_) <= 2.0f;
                    bool ahead = forwardDistance > 0.f;
                    bool inLaneBand = std::abs(lateralOffset) <= kInLaneBand;
                    bool isClosing = closingSpeed > 0.25f;
                    bool targetIsSlow = targetForwardSpeed < 12.0f; // Más permisivo: 12.0 en lugar de 8.0
                    bool closeBlock = forwardDistance < (avoid.colide_distance * (0.95f + 0.15f * aggression)); // Más cercano
                    bool speedLocked = ownForwardSpeed <= (targetForwardSpeed + (5.0f + aggression * 3.0f)); // Más permisivo
                    // Lógica de impaciencia: si lleva tiempo detrás, forzar adelantamiento
                    if (hasTarget && ahead && inLaneBand && forwardDistance < (avoid.colide_distance * 1.5f)) {
                        avoid.patienceTimer += 1.0f / 60.0f; // Asumiendo 60 FPS
                        if (avoid.patienceTimer > avoid.maxPatience) {
                            avoid.patienceTimer = avoid.maxPatience;
                        }
                    } else {
                        avoid.patienceTimer *= 0.95f; // Decaer gradualmente
                    }
                    
                    bool impatient = avoid.patienceTimer > avoid.impatienceThreshold;
                    bool passCandidate = closeBlock && (targetIsSlow || speedLocked || impatient);
                    float reactDistance = std::min(avoid.colide_distance * 0.85f, kCloseReactDistance * 1.5f); // Más distancia
                    reactDistance *= clampf(0.95f + aggression * 0.25f, 0.85f, 1.35f); // Más sensible a agresión
                    bool nearThreat = forwardDistance < reactDistance;

                    float lateralFromPathCenter = 0.f;
                    bool canGoRight = true;
                    bool canGoLeft = true;
                    if (auto *seekCmp = EM.seek_comp.Get(&e); seekCmp)
                    {
                        Vector3D pathOffset = phy.position - seekCmp->seekPosition;
                        lateralFromPathCenter = Vector3D::dot(pathOffset, right);
                        canGoRight = lateralFromPathCenter < (kRoadHalfWidth - kRoadMargin);
                        canGoLeft = lateralFromPathCenter > -(kRoadHalfWidth - kRoadMargin);
                    }

                    // Mantener el modo de adelantamiento mientras el objetivo siga bloqueando delante.
                    bool keepEvade = avoid.evade && hasTarget && sameHeight && ahead && forwardDistance < (avoid.colide_distance * 1.3f);
                    if (!keepEvade)
                    {
                        avoid.evade = false;
                        avoid.evade_side = 0.f;
                        avoid.overtakeLockFrames = 0;
                    }

                    // Objetivo solo lateral: acelerar para progresar, sin entrar en frenado/evasion frontal.
                    if (hasTarget && sideOnlyTarget && sameHeight && !ahead && forwardDistance > -1.5f)
                    {
                        // Si el coche viene por lateral/trasera cercana, ceder paso de forma clara.
                        bool closeBehind = (forwardDistance < 0.8f) && (std::fabs(lateralOffset) < 4.2f);
                        if (closeBehind && avoid.yieldFrames == 0)
                        {
                            avoid.yieldFrames = 26;
                            avoid.overtakeLockFrames = 0;
                            avoid.evade = false;
                            avoid.evade_side = 0.f;
                        }

                        if (avoid.yieldFrames > 0)
                        {
                            phy.brake = true;
                            phy.moveForce = 0.f;
                            phy.rotationDelta = phy.currentTurn * 0.6f;
                        }
                        else
                        {
                            phy.brake = false;
                            // Empuje moderado: suficiente para no dudar, pero sin favorecer runaway del lider.
                            float sideForce = 14.0f + 8.0f * (aggression - 0.8f);
                            phy.moveForce = clampf(std::max(phy.moveForce, sideForce), 10.f, 28.f);
                        }

                        avoid.evade = false;
                        avoid.evade_side = 0.f;
                        avoid.distance = 0.f;
                        return;
                    }

                    // FORZAR ADELANTAMIENTO: Si hay un vehículo delante en el mismo carril, intentar adelantar
                    bool shouldReact = hasTarget && sameHeight && ahead && inLaneBand && avoid.yieldFrames == 0;
                    
                    // DEBUG: Log para verificar condiciones
                    static int debugCounter2 = 0;
                    if (debugCounter2++ % 30 == 0 && hasTarget) { // Cada 0.5 segundos aprox
                        std::cout << "[DEBUG ADELANTO] Bot " << e.id 
                                  << " - hasTarget:" << hasTarget
                                  << " ahead:" << ahead 
                                  << " inLaneBand:" << inLaneBand
                                  << " sameHeight:" << sameHeight
                                  << " forwardDistance:" << forwardDistance
                                  << " targetSpeed:" << targetForwardSpeed
                                  << " ownSpeed:" << ownForwardSpeed
                                  << " shouldReact:" << shouldReact
                                  << std::endl;
                    }

                    if (shouldReact) {
                        // SIEMPRE intentar adelantar cuando hay vehículo delante
                        passCandidate = true; // Forzar adelantamiento
                        
                        // DEBUG: Log cuando intenta reaccionar
                        std::cout << "[DEBUG ADELANTO] Bot " << e.id << " FORZANDO ADELANTO - forwardDistance:" << forwardDistance 
                                  << " targetSpeed:" << targetForwardSpeed << " ownSpeed:" << ownForwardSpeed << std::endl;
                        // DEBUG: Log cuando intenta reaccionar
                        std::cout << "[DEBUG ADELANTO] Bot " << e.id << " REACCIONA - passCandidate:" << passCandidate 
                                  << " evade:" << avoid.evade << " isClosing:" << isClosing << std::endl;
                        float distanceNorm = clampf(forwardDistance / (avoid.colide_distance + 0.001f), 0.f, 1.f);
                        float risk = 1.f - distanceNorm;
                        risk = clampf(risk, 0.f, 1.f);

                        if (passCandidate)
                        {
                            avoid.evade = true;
                            if (avoid.evade_side == 0.f)
                            {
                                float freeRight = (kRoadHalfWidth - kRoadMargin) - lateralFromPathCenter;
                                float freeLeft = (kRoadHalfWidth - kRoadMargin) + lateralFromPathCenter;

                                if (canGoRight && canGoLeft)
                                {
                                    if (std::fabs(freeRight - freeLeft) < 0.35f)
                                    {
                                        avoid.evade_side = ((e.id & 1u) == 0u) ? 1.f : -1.f;
                                    }
                                    else
                                    {
                                        avoid.evade_side = (freeRight > freeLeft) ? 1.f : -1.f;
                                    }
                                }
                                else if (canGoRight)
                                {
                                    avoid.evade_side = 1.f;
                                }
                                else if (canGoLeft)
                                {
                                    avoid.evade_side = -1.f;
                                }
                                else
                                {
                                    avoid.evade = false;
                                }

                                if (avoid.evade)
                                {
                                    avoid.overtakeLockFrames = 64;
                                }
                            }
                        }
                        bool overtakingMode = avoid.evade;

                        if (overtakingMode)
                        {
                            if (avoid.evade_side > 0.f && !canGoRight)
                            {
                                if (canGoLeft)
                                {
                                    avoid.evade_side = -1.f;
                                    avoid.overtakeLockFrames = 44;
                                }
                                else
                                {
                                    avoid.evade = false;
                                }
                            }
                            else if (avoid.evade_side < 0.f && !canGoLeft)
                            {
                                if (canGoRight)
                                {
                                    avoid.evade_side = 1.f;
                                    avoid.overtakeLockFrames = 44;
                                }
                                else
                                {
                                    avoid.evade = false;
                                }
                            }

                            // Mientras dura el lock, no permitir cambios de lado por ruido.
                            if (avoid.evade && avoid.overtakeLockFrames > 0)
                            {
                                avoid.lateralMemory = avoid.evade_side;
                            }
                            overtakingMode = avoid.evade;
                        }

                        float sideSign = 0.f;
                        if (overtakingMode)
                        {
                            sideSign = avoid.evade_side;
                            avoid.lateralMemory = sideSign;
                        }
                        else
                        {
                            bool preferCruiseSide = ahead && nearThreat;
                            sideSign = preferCruiseSide ? avoid.cruiseSide : ((lateralOffset >= 0.f) ? -1.f : 1.f);
                            if (sideSign > 0.f && !canGoRight)
                            {
                                sideSign = canGoLeft ? -1.f : 0.f;
                            }
                            else if (sideSign < 0.f && !canGoLeft)
                            {
                                sideSign = canGoRight ? 1.f : 0.f;
                            }

                            // Evita alternancias izquierda/derecha cuando el objetivo esta casi centrado.
                            if (std::fabs(lateralOffset) < kLateralDeadZone)
                            {
                                sideSign = avoid.cruiseSide;
                                if (sideSign > 0.f && !canGoRight)
                                {
                                    sideSign = canGoLeft ? -1.f : 0.f;
                                }
                                else if (sideSign < 0.f && !canGoLeft)
                                {
                                    sideSign = canGoRight ? 1.f : 0.f;
                                }
                            }

                            // Histeresis: evita invertir giro por pequeñas variaciones de objetivo.
                            if (sideSign != 0.f && avoid.lateralMemory != 0.f && sideSign != avoid.lateralMemory &&
                                std::fabs(lateralOffset) < 4.6f)
                            {
                                sideSign = avoid.lateralMemory;
                            }

                            if (sideSign == 0.f)
                            {
                                avoid.lateralMemory *= 0.93f;
                                if (std::fabs(avoid.lateralMemory) < 0.1f)
                                {
                                    avoid.lateralMemory = avoid.cruiseSide;
                                }
                                sideSign = avoid.lateralMemory;
                            }
                            else
                            {
                                avoid.lateralMemory = sideSign;
                            }
                        }

                        // Progreso lateral hacia el lado elegido de adelantamiento.
                        float lateralProgress = sideSign * lateralOffset;
                        bool openedSide = lateralProgress > 2.0f;

                        // Evasión normal o maniobra de adelantamiento cuando el de delante va muy lento/parado.
                        float desiredTurn = 0.f;
                        if (overtakingMode)
                        {
                            float baseTurn = openedSide ? 0.50f : 1.0f;
                            desiredTurn = sideSign * clampf(baseTurn + risk * 0.30f, 0.50f, 1.0f);
                        }
                        else
                        {
                            desiredTurn = sideSign * (0.16f + 0.34f * risk);

                            // Si no hay preferencia lateral clara, amortiguar el giro residual.
                            if (sideSign == 0.f)
                            {
                                desiredTurn = 0.f;
                            }
                        }

                        // Recentrado tras curva: evita que, al salir recto, el coche se quede por fuera.
                        if (!overtakingMode)
                        {
                            const float roadLimit = kRoadHalfWidth - kRoadMargin;
                            float centerOffsetNorm = 0.f;
                            if (roadLimit > 0.001f)
                            {
                                centerOffsetNorm = clampf(lateralFromPathCenter / roadLimit, -1.f, 1.f);
                            }

                            float absOffset = std::fabs(centerOffsetNorm);
                            if (absOffset > 0.42f)
                            {
                                float inwardSign = (centerOffsetNorm > 0.f) ? -1.f : 1.f;
                                float inwardBias = clampf((absOffset - 0.42f) * 1.15f, 0.f, 0.55f);
                                desiredTurn += inwardSign * inwardBias;
                            }
                        }

                        // Guardarrail: cerca del borde, no permitir giro hacia fuera del camino.
                        const float roadLimit = kRoadHalfWidth - kRoadMargin;
                        float rightSpace = roadLimit - lateralFromPathCenter;
                        float leftSpace = roadLimit + lateralFromPathCenter;

                        if (desiredTurn > 0.f) // giro a derecha
                        {
                            if (rightSpace < kEdgeHardZone)
                            {
                                desiredTurn = -0.55f; // corrección fuerte hacia dentro
                            }
                            else if (rightSpace < kEdgeSoftZone)
                            {
                                desiredTurn = std::min(desiredTurn, 0.12f);
                            }
                        }
                        else if (desiredTurn < 0.f) // giro a izquierda
                        {
                            if (leftSpace < kEdgeHardZone)
                            {
                                desiredTurn = 0.55f; // corrección fuerte hacia dentro
                            }
                            else if (leftSpace < kEdgeSoftZone)
                            {
                                desiredTurn = std::max(desiredTurn, -0.12f);
                            }
                        }

                        // Limitar cuanto puede cambiar la orden de giro por frame.
                        float maxDeltaTurn = overtakingMode ? 0.12f : 0.08f;
                        float turnDelta = desiredTurn - phy.currentTurn;
                        turnDelta = clampf(turnDelta, -maxDeltaTurn, maxDeltaTurn);
                        desiredTurn = phy.currentTurn + turnDelta;

                        float turnBlend = clampf(phy.turnInertia * (overtakingMode ? 1.3f : 0.85f), 0.06f, 0.36f);
                        phy.currentTurn = phy.currentTurn * (1.f - turnBlend) + desiredTurn * turnBlend;
                        phy.rotationDelta = phy.currentTurn;

                        // Frenado progresivo: en modo adelantamiento priorizar mantener empuje.
                        float brakeStrength = clampf(risk * 0.8f + closingSpeed * 0.05f, 0.f, 1.f);
                        if (overtakingMode)
                        {
                            // Adelantar manteniendo velocidad, pero primero ganando lateral.
                            phy.brake = false;
                            float baseOvertakeForce = openedSide ? (22.f + 5.0f * aggression) : (12.f + 3.0f * aggression);
                            float overtakeForce = baseOvertakeForce + (8.0f + 3.0f * aggression) * risk;
                            phy.moveForce = clampf(overtakeForce, 12.f, 34.f);
                        }
                        else
                        {
                            phy.brake = brakeStrength > 0.35f;
                            float targetMoveForce = 20.f * (1.f - brakeStrength);

                            // Si vamos cerca del borde, bajar un poco empuje para facilitar volver al centro.
                            const float roadLimit = kRoadHalfWidth - kRoadMargin;
                            if (roadLimit > 0.001f)
                            {
                                float edgeRatio = std::fabs(lateralFromPathCenter) / roadLimit;
                                if (edgeRatio > 0.72f)
                                {
                                    float edgeScale = clampf(1.0f - (edgeRatio - 0.72f) * 0.65f, 0.55f, 1.0f);
                                    targetMoveForce *= edgeScale;
                                }
                            }

                            if (phy.brake) {
                                targetMoveForce *= 0.4f;
                            }
                            phy.moveForce = clampf(targetMoveForce, 2.f, 24.f);
                        }
                    } else {
                        avoid.evade = false;
                        avoid.evade_side = 0.f;
                        avoid.lateralMemory *= 0.9f;
                        if (std::fabs(avoid.lateralMemory) < 0.1f)
                        {
                            avoid.lateralMemory = 0.f;
                        }
                        avoid.distance = 0.f;
                    }
                
                }
            }
        );
    }
}
