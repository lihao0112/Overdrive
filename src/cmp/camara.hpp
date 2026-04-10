#pragma once

#include "../Types/Vector3D.hpp"

namespace CMP{
    enum class CameraMode {
        THIRD_PERSON = 0,
        FIRST_PERSON = 1,
        TOP_DOWN = 2
    };

    struct camara{
        Vector3D position, target, up;
        float fovy;
        CameraMode mode = CameraMode::FIRST_PERSON;
        
        // Mejoras para cรกmara dinรกmica
        float smoothSpeed = 8.0f;           // Velocidad de suavizado (interpolaciรณn) - mรกs rรกpido
        float rotationSmoothness = 4.0f;    // Suavizado de rotaciรณn - mรกs rรกpido
        float fovSmoothness = 3.0f;         // Suavizado de FOV
        
        // Offsets dinรกmicos (ajustados para mejor visibilidad)
        Vector3D baseOffset = {0.0f, 3.0f, -3.5f};      // Offset base tercera persona: mรกs alto (3.0f) y mรกs cerca del coche (-3.5f)
        Vector3D speedOffsetMultiplier = {0.0f, 0.1f, -0.003f}; // Y aumenta con velocidad, Z mรกs negativo con velocidad (reducido)
        Vector3D turnOffsetMultiplier = {0.05f, 0.0f, 0.0f};   // X se desplaza en curvas (mรญnimo)
        
        // Efectos de cรกmara
        float shakeIntensity = 0.0f;
        float shakeTimer = 0.0f;
        float shakeFrequency = 15.0f;
        
        float impactShake = 0.0f;
        float nitroFovBoost = 5.0f;         // Incremento de FOV durante nitro (muy reducido)
        float driftTilt = 0.0f;             // Inclinaciรณn lateral durante derrape
        float maxDriftTilt = 5.0f;          // Mรกxima inclinaciรณn por derrape (muy reducido)
        
        // Seguimiento predictivo (mรญnimo para evitar movimientos excesivos)
        float predictionAmount = 0.1f;      // Cuรกnto predecir movimiento futuro (mรญnimo)
        float predictionSmoothness = 2.0f;
        
        // Estado interno para interpolaciรณn
        Vector3D smoothedPosition;
        Vector3D smoothedTarget;
        float smoothedFovy;
        float currentTilt = 0.0f;

        // Rotación estable para efectos tipo jabón
        float stableRotation = 0.0f;
        bool hasStableRotation = false;

        // Mรฉtodos de ayuda
        void applyShake(float intensity, float duration = 0.3f) {
            shakeIntensity = intensity;
            shakeTimer = duration;
        }
        
        void reset() {
            smoothedPosition = position;
            smoothedTarget = target;
            smoothedFovy = fovy;
            currentTilt = 0.0f;
        }
    };
}
