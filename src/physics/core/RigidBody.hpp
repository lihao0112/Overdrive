#pragma once

#include "../Types/Vector3D.hpp"
#include "Constants.hpp"

namespace CMP
{
    enum class BodyType
    {
        DYNAMIC,    // Se mueve bajo fuerzas
        KINEMATIC,  // Se mueve manualmente, no afectado por fuerzas
        STATIC      // No se mueve
    };

    enum class PhysicsMaterial
    {
        METAL,
        RUBBER,
        WOOD,
        CONCRETE,
        ICE,
        CUSTOM
    };

    struct RigidBodySettings
    {
        float mass = 1.0f;
        float linearDrag = 0.1f;       // Resistencia del aire/fluido
        float angularDrag = 0.1f;      // Resistencia rotacional
        float friction = 0.5f;         // Fricción en contacto
        float restitution = 0.2f;      // Elasticidad en impactos (0-1)
        BodyType bodyType = BodyType::DYNAMIC;
        PhysicsMaterial material = PhysicsMaterial::METAL;
        bool useGravity = true;
        bool isKinematic = false;
    };

    struct RigidBody
    {
        // Transformación
        Vector3D position{0, 0, 0};
        Vector3D rotation{0, 0, 0};  // Ángulos de Euler en grados

        // Velocidades
        Vector3D linearVelocity{0, 0, 0};
        Vector3D angularVelocity{0, 0, 0};  // Rotación en rad/s

        // Fuerzas acumuladas
        Vector3D force{0, 0, 0};
        Vector3D torque{0, 0, 0};  // Momento de rotación

        // Aceleración
        Vector3D acceleration{0, 0, 0};
        Vector3D angularAcceleration{0, 0, 0};

        // Configuración
        RigidBodySettings settings;

        // Matriz de inercia (para rotación)
        float inertia = 1.0f;  // Momento de inercia simplificado

        // Control de movimiento
        bool isAwake = true;
        float sleepThreshold = 0.01f;  // Velocidad mínima para activar sueño
        float sleepTimer = 0.0f;

        // Flags
        bool affectedByGravity = true;
        bool canCollide = true;
    };

    // Para compatibilidad con código anterior
    struct physic : public RigidBody
    {
        Vector3D axis_of_rotation{0, 0, 0};
        float rotationDelta{0.f};
        float lateralFriction{0.4f};
        float steerStrength{0.8f};
        float maxSpeed = 50.0f;
        float moveForce{0.f};
        bool brake{false};
        Vector3D dir{0, 0, 0};

        // Constructor de compatibilidad
        physic()
        {
            settings.mass = 1.0f;
            settings.friction = 0.5f;
        }
    };
}
