#pragma once
#include "../Types/Vector3D.hpp"
#include "../fachada/arbol_de_escena/arbol_de_escena.hpp"

namespace CMP
{
    struct transform
    {
        NM::Node* nodo{ nullptr };
        
        // Transformación local (fuente: árbol de escena)
        Vector3D localPosition{0.f, 0.f, 0.f};
        Vector3D localRotation{0.f, 0.f, 0.f};
        Vector3D localScale{1.f, 1.f, 1.f};
        
        // Transformaciones visuales avanzadas (separadas de física)
        float visualRotation{0.f};         // Rotación visual (suavizada)
        float rollAngle{0.f};              // Inclinación lateral (banking) en grados
        float pitchAngle{0.f};             // Inclinación forward/backward en grados
        float suspensionOffset{0.f};       // Desplazamiento vertical por suspensión
        float driftTilt{0.f};              // Inclinación extra durante derrape
        
        // Estados de interpolación
        float targetRoll{0.f};
        float targetPitch{0.f};
        float rollSpeed{8.0f};             // Velocidad de inclinación lateral
        float pitchSpeed{6.0f};            // Velocidad de inclinación forward/backward
        float rotationSmoothness{0.2f};    // Suavizado de rotación (0-1, más alto = más suave)
        
        // Efectos temporales
        float nitroShake{0.f};             // Vibración por nitro (0-1)
        float impactShake{0.f};            // Vibración por impacto
        float shakeTimer{0.f};             // Temporizador de vibración
        
        // Transformaciones finales calculadas
        Vector3D visualPosition{0.f, 0.f, 0.f};
        Vector3D visualScale{1.f, 1.f, 1.f};
        Vector3D visualAxis{0.f, 1.f, 0.f};
        
        // Métodos de ayuda
        void pullFromNode()
        {
            if (!nodo) return;
            localPosition = nodo->getTraslation();
            localRotation = nodo->getRotation();
            localScale = nodo->getScale();
        }

        void pushToNode()
        {
            if (!nodo) return;
            nodo->setTraslation(localPosition);
            nodo->setRotation(localRotation);
            nodo->setScale(localScale);
        }

        void reset()
        {
            rollAngle = 0.f;
            pitchAngle = 0.f;
            suspensionOffset = 0.f;
            driftTilt = 0.f;
            nitroShake = 0.f;
            impactShake = 0.f;
            visualRotation = 0.f;
        }
        
        void setTargetRoll(float target, float speedMultiplier = 1.0f)
        {
            targetRoll = target;
            rollSpeed = 8.0f * speedMultiplier;
        }
        
        void setTargetPitch(float target, float speedMultiplier = 1.0f)
        {
            targetPitch = target;
            pitchSpeed = 6.0f * speedMultiplier;
        }
    };
} // namespace CMP
