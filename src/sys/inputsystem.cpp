#include "inputsystem.hpp"
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"

#include "../fachada/inputs/input.hpp"
#include <cmath>
#include <string>

constexpr float freno{1.2f};

namespace SYS
{
    InputSystem::InputSystem( NM::NeverMind const& renderer )
        : realInput{ NM::factory{}.CreateInput() }
    {
        if ( realInput ) {
            realInput->init( renderer );
        }
    }

    void InputSystem::update(EntityManager &entityManager)
    {
        entityManager.entities.ForEach(
            [&](Entity &en)
            {

                if (en.HasComponentPair<CMP::input, CMP::physic>())
                {
                    CMP::input &input = *entityManager.input_comp.Get(&en);
                    CMP::physic *phys = entityManager.physics_comp.Get(&en);
                    phys->force = {0, 0, 0};

                    // Actualizar cooldown del kick de nitro
                    constexpr float dt = 1.0f / 60.0f; // Asume update a 60 FPS
                    if (!phys->nitroActive)
                    {
                        phys->nitroKickCooldown += dt;
                        if (phys->nitroKickCooldown > 2.0f) phys->nitroKickCooldown = 2.0f;
                    }

                    // Al principio del ForEach de InputSystem::update
                    bool engineDisabled = false;

                    if (en.HasComponent<CMP::ItemEffectComponent>()) {
                        auto* effect = entityManager.item_effect_comp.Get(&en);

                        if (effect->engine_disabled) {
                            engineDisabled = true;
                        }

                        if (effect->is_immobilized) {
                            phys->moveForce = 0.0f;
                            phys->rotationDelta = 0.0f;
                            phys->nitroActive = false;
                            phys->currentTurn = 0.0f;
                            return;
                        }
                    }
                    
                    // Movimiento adelante/atrás
                    if (!engineDisabled)
                    {
                        if (realInput->pressedKey(input.teclas->getKeyForward()))
                        {
                            phys->moveForce = 26.f;
                        }
                        if (realInput->pressedKey(input.teclas->getKeyBack()))
                        {
                            phys->moveForce = -26.f / 3;
                        }
                    }
                    else
                    {
                        phys->moveForce = 0.0f; // aseguramos que no acelera
                    }

                    if (realInput->notPressedKey(input.teclas->getKeyForward()) &&
                        realInput->notPressedKey(input.teclas->getKeyBack()))
                        phys->moveForce = 0.f;

                    // Giro tipo juego de carreras: entrada progresiva + autocentrado + menor giro a alta velocidad.
                    const bool turningRight = realInput->pressedKey(input.teclas->getKeyRight());
                    const bool turningLeft = realInput->pressedKey(input.teclas->getKeyLeft());

                    float targetTurn = 0.f;
                    if (turningRight && !turningLeft)
                    {
                        targetTurn = -1.f;
                    }
                    else if (turningLeft && !turningRight)
                    {
                        targetTurn = 1.f;
                    }

                    const float speedMag = std::sqrt(phys->speed.x_ * phys->speed.x_ + phys->speed.z_ * phys->speed.z_);
                    const float safeMaxSpeed = (phys->maxSpeed > 1.0f) ? phys->maxSpeed : 1.0f;

                    float speedRatio = speedMag / safeMaxSpeed;
                    if (speedRatio < 0.0f)
                    {
                        speedRatio = 0.0f;
                    }
                    if (speedRatio > 1.0f)
                    {
                        speedRatio = 1.0f;
                    }

                    // Mantener autoridad de giro incluso a velocidad alta.
                    float turnScale = 1.0f - (0.20f * speedRatio);
                    if (turnScale < 0.80f)
                    {
                        turnScale = 0.80f;
                    }

                    float responseRate = phys->turnInertia;
                    if (responseRate < 0.20f)
                    {
                        responseRate = 0.20f;
                    }
                    if (responseRate > 1.0f)
                    {
                        responseRate = 1.0f;
                    }

                    // Pulsando: respuesta rapida. Soltando: vuelve al centro aun mas rapido.
                    const float activeResponseRate = responseRate * 2.3f;
                    float recenterRate = responseRate * 2.8f;
                    float clampedActiveResponseRate = activeResponseRate;
                    if (clampedActiveResponseRate > 1.0f)
                    {
                        clampedActiveResponseRate = 1.0f;
                    }
                    if (recenterRate > 1.0f)
                    {
                        recenterRate = 1.0f;
                    }

                    const float blendRate = (targetTurn == 0.0f) ? recenterRate : clampedActiveResponseRate;
                    phys->currentTurn += (targetTurn - phys->currentTurn) * blendRate;

                    if (targetTurn == 0.0f && std::fabs(phys->currentTurn) < 0.001f)
                    {
                        phys->currentTurn = 0.0f;
                    }

                    phys->rotationDelta = phys->currentTurn * phys->turnSpeed * turnScale;


                    phys->brake = false;

                    // Salto con espacio
                    if (realInput->pressedKey(input.teclas->getKeySpace()) && !phys->jumping)
                    {
                        phys->jumping = true;
                        phys->jumpTimer = 0.5f; // Duración del salto en segundos
                        phys->jumpHeight = 0.f;
                    }

                    // Nitro con shift (sistema tipo Asphalt)
                    if (realInput->pressedKey(input.teclas->getKeyShift()) && phys->nitroAmount > 0.f)
                    {
                        // Solo activar nitro y el kick si estaba apagado Y cooldown suficiente
                        if (!phys->nitroActive && phys->nitroKickCooldown > 0.5f)
                        {
                            phys->nitroActive = true;
                            phys->nitroJustActivated = true; // Activar patada inicial
                            phys->nitroKickCooldown = 0.0f;
                        }
                        // Si ya está activo, no volver a activar el kick
                    }
                    else if (!realInput->pressedKey(input.teclas->getKeyShift()))
                    {
                        // Desactivar nitro al soltar shift
                        phys->nitroActive = false;
                        phys->nitroJustActivated = false;
                    }

                    // Derrape con ctrl
                    if (realInput->pressedKey(input.teclas->getKeyCtrl()) && !phys->drifting)
                    {
                        // Solo puede iniciar derrape si está girando y tiene velocidad
                        float speedMag = std::sqrt(phys->speed.x_ * phys->speed.x_ + phys->speed.z_ * phys->speed.z_);
                        if (speedMag > 5.0f && std::fabs(phys->currentTurn) > 0.3f)
                        {
                            phys->drifting = true;
                            phys->driftTimer = 0.f;
                            phys->driftBoostAccumulator = 0.f;
                            phys->nitroBoostAccumulated = 0.f;
                        }
                    }

                    // Soltar derrape
                    if (!realInput->pressedKey(input.teclas->getKeyCtrl()) && phys->drifting)
                    {
                        phys->drifting = false;
                        // Aplicar impulso de nitro acumulado si se mantuvo suficiente tiempo
                        if (phys->driftTimer > 0.8f && phys->nitroBoostAccumulated > 0.1f)
                        {
                            // Solo activar nitro y el kick si estaba apagado Y cooldown suficiente
                            if (!phys->nitroActive && phys->nitroKickCooldown > 0.5f)
                            {
                                phys->nitroActive = true;
                                phys->nitroJustActivated = true;
                                phys->nitroKickCooldown = 0.0f;
                            }
                            // El nitro acumulado aumenta la fuerza del nitro temporalmente
                            phys->nitroForce = 22.0f + phys->nitroBoostAccumulated * 12.0f;
                        }
                        phys->driftTimer = 0.f;
                        phys->nitroBoostAccumulated = 0.f;
                    }

                    // Si el nitro se acaba, desactivar automáticamente
                    if (phys->nitroActive && phys->nitroAmount <= 0.f)
                    {
                        phys->nitroActive = false;
                    }

                    // Cambio de modo de cámara
                    if (realInput->justPressedKey(input.teclas->getKeyCameraMode()))
                    {
                        if (en.HasComponent<CMP::camara>())
                        {
                            CMP::camara *camera = entityManager.camera_comp.Get(&en);
                            // Ciclar entre los tres modos de cámara
                            switch (camera->mode)
                            {
                            case CMP::CameraMode::THIRD_PERSON:
                                camera->mode = CMP::CameraMode::FIRST_PERSON;
                                break;
                            case CMP::CameraMode::FIRST_PERSON:
                                camera->mode = CMP::CameraMode::TOP_DOWN;
                                break;
                            case CMP::CameraMode::TOP_DOWN:
                                camera->mode = CMP::CameraMode::THIRD_PERSON;
                                break;
                            }
                        }
                    }
                }
            });
    }

    KeyCode InputSystem::getKeyPressed() { return realInput->getPressedKey(); }

    KeyCode InputSystem::getKeyDown() { return realInput->getKeyDown(); }

    bool InputSystem::keyPressed(int key) { return realInput->pressedKey(key); }

    bool InputSystem::keyJustPressed(int key) { return realInput->justPressedKey(key); }

    float InputSystem::mouseX() { return realInput->mouseX(); }

    float InputSystem::mouseY() { return realInput->mouseY(); }

    bool InputSystem::mouseButtonJustPressed(int button) { return realInput->mouseButtonJustPressed(button); }

    std::string InputSystem::keyToString(KeyCode key)
    {
        bool shift = realInput->pressedKey(KEYCODE_LEFT_SHIFT) || realInput->pressedKey(KEYCODE_RIGHT_SHIFT);
        bool altGr = realInput->pressedKey(KEYCODE_RIGHT_ALT);
        if (key >= KEYCODE_A && key <= KEYCODE_Z)
            return std::string(1, shift ? 'A' + (key - KEYCODE_A) : 'a' + (key - KEYCODE_A));
        // Letters A-Z
        if (key >= KEYCODE_0 && key <= KEYCODE_9)
        {
            if (!shift && !altGr)
                return std::string(1, '0' + (key - KEYCODE_0));

            // AltGr number symbols
            if (altGr)
            {
                switch (key)
                {
                case KEYCODE_2:
                    return "@";
                case KEYCODE_3:
                    return "#";
                case KEYCODE_4:
                    return "€";
                case KEYCODE_7:
                    return "{";
                case KEYCODE_8:
                    return "[";
                case KEYCODE_9:
                    return "]";
                case KEYCODE_0:
                    return "}";
                case KEYCODE_MINUS:
                    return "\\";
                case KEYCODE_EQUAL:
                    return "|";
                default:
                    return "";
                }
            }

            // Shifted number symbols
            if (shift)
            {
                switch (key)
                {
                case KEYCODE_1:
                    return "!";
                case KEYCODE_2:
                    return "\"";
                case KEYCODE_3:
                    return "·";
                case KEYCODE_4:
                    return "$";
                case KEYCODE_5:
                    return "%";
                case KEYCODE_6:
                    return "&";
                case KEYCODE_7:
                    return "/";
                case KEYCODE_8:
                    return "(";
                case KEYCODE_9:
                    return ")";
                case KEYCODE_0:
                    return "=";
                default:
                    return "";
                }
            }
        }

        // Numpad keys
        switch (key)
        {
        case KEYCODE_KP_0:
            return "0";
        case KEYCODE_KP_1:
            return "1";
        case KEYCODE_KP_2:
            return "2";
        case KEYCODE_KP_3:
            return "3";
        case KEYCODE_KP_4:
            return "4";
        case KEYCODE_KP_5:
            return "5";
        case KEYCODE_KP_6:
            return "6";
        case KEYCODE_KP_7:
            return "7";
        case KEYCODE_KP_8:
            return "8";
        case KEYCODE_KP_9:
            return "9";
        case KEYCODE_KP_DECIMAL:
            return ".";
        case KEYCODE_KP_DIVIDE:
            return "/";
        case KEYCODE_KP_MULTIPLY:
            return "*";
        case KEYCODE_KP_SUBTRACT:
            return "-";
        case KEYCODE_KP_ADD:
            return "+";
        case KEYCODE_KP_EQUAL:
            return "=";
        default:
            break;
        }

        // Common punctuation
        switch (key)
        {
        case KEYCODE_SPACE:
            return " ";
        case KEYCODE_APOSTROPHE:
            return shift ? "\"" : "'";
        case KEYCODE_COMMA:
            return shift ? "<" : ",";
        case KEYCODE_MINUS:
            return shift ? "_" : "-";
        case KEYCODE_PERIOD:
            return shift ? ">" : ".";
        case KEYCODE_SLASH:
            return shift ? "?" : "/";
        case KEYCODE_SEMICOLON:
            return shift ? ":" : ";";
        case KEYCODE_EQUAL:
            return shift ? "+" : "=";
        case KEYCODE_LEFT_BRACKET:
            return shift ? "{" : "[";
        case KEYCODE_BACKSLASH:
            return shift ? "|" : "\\";
        case KEYCODE_RIGHT_BRACKET:
            return shift ? "}" : "]";
        case KEYCODE_GRAVE_ACCENT:
            return shift ? "~" : "`";
        default:
            return "";
        }
    }

} // namespace SYS
