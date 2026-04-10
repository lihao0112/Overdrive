#pragma once
#include <cmath>

struct CarPhysicsState
{
    float px{}, py{}, pz{};
    float vx{}, vy{}, vz{};
    float rotation{};
    float rotationDelta{};

    float moveForce{};
    float mass{1.0f};

    float friction{0.5f};
    float lateralFriction{0.4f};
    float steerStrength{0.8f};

    float maxSpeed{100.0f};

    float groundHeight{0.0f};
    float collisionRadius{2.0f};

    bool brake{false};
};


// Input → fuerzas (aplicar inputs del jugador al estado físico)
inline void ApplyInputToCar(
    CarPhysicsState& phys,
    bool forward,
    bool backward,
    bool left,
    bool right,
    bool brake
)
{
    // Dirección basada en rotación
    float rad = phys.rotation * (3.14159265f / 180.0f);
    float dirX = std::sin(rad);
    float dirZ = std::cos(rad);
    
    // Acelerar/frenar
    if (forward)
    {
        phys.vx += dirX * phys.moveForce;
        phys.vz += dirZ * phys.moveForce;
    }
    if (backward)
    {
        phys.vx -= dirX * phys.moveForce * 0.5f;
        phys.vz -= dirZ * phys.moveForce * 0.5f;
    }
    
    // Giro (solo si hay velocidad)
    float speed = std::sqrt(phys.vx * phys.vx + phys.vz * phys.vz);
    if (speed > 0.1f)
    {
        if (left)  phys.rotationDelta = -phys.steerStrength;
        if (right) phys.rotationDelta =  phys.steerStrength;
    }
    
    phys.brake = brake;
}


// Física mínima: pos += vel * dt (con fricción básica)
inline void CarPhysicsStep(CarPhysicsState& phys, float dt)
{
    // Aplicar rotación
    phys.rotation += phys.rotationDelta * dt * 60.0f;
    phys.rotationDelta *= 0.9f; // Decay del giro
    
    // Limitar velocidad máxima
    float speed = std::sqrt(phys.vx * phys.vx + phys.vz * phys.vz);
    if (speed > phys.maxSpeed)
    {
        float scale = phys.maxSpeed / speed;
        phys.vx *= scale;
        phys.vz *= scale;
    }
    
    // Aplicar fricción
    float frictionFactor = phys.brake ? 0.85f : (1.0f - phys.friction * dt);
    phys.vx *= frictionFactor;
    phys.vz *= frictionFactor;
    
    // Actualizar posición: pos += vel * dt
    phys.px += phys.vx * dt;
    phys.py += phys.vy * dt;
    phys.pz += phys.vz * dt;
    
    // Mantener en el suelo
    if (phys.py < phys.groundHeight)
    {
        phys.py = phys.groundHeight;
        phys.vy = 0.0f;
    }
}

// Interpolación lineal simple
inline float LerpFloat(float a, float b, float t)
{
    return a + (b - a) * t;
}

// Interpolación de ángulos (maneja wrap-around)
inline float LerpAngle(float a, float b, float t)
{
    float diff = b - a;
    
    // Normalizar diferencia a [-180, 180]
    while (diff > 180.0f) diff -= 360.0f;
    while (diff < -180.0f) diff += 360.0f;
    
    return a + diff * t;
}
