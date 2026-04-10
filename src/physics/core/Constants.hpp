#pragma once

namespace Physics
{
    // Constantes globales
    constexpr float GRAVITY = 9.81f;
    constexpr float PHYSICS_ITERATIONS = 100;
    constexpr float SLEEP_TIME_THRESHOLD = 0.5f;
    constexpr float MIN_VELOCITY_THRESHOLD = 0.001f;
    constexpr float MAX_DELTA_TIME = 0.016f;  // Max 60 FPS
    constexpr float PI = 3.14159265359f;
    constexpr float RAD_TO_DEG = 57.2957795f;
    constexpr float DEG_TO_RAD = 0.0174532925f;
}
