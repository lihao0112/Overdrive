#pragma once

#include "../Types/Vector3D.hpp"
#include <cmath>
#include <vector>

namespace CMP
{
    enum class ColliderType
    {
        BOX,
        SPHERE,
        CAPSULE,
        PLANE,
        MESH
    };

    struct Collider
    {
        ColliderType type;
        Vector3D offset{0, 0, 0};  // Offset local respecto al RigidBody
        bool isTrigger = false;     // Si es true, no genera colisión física
        bool enabled = true;

        virtual ~Collider() = default;
    };

    struct BoxCollider : public Collider
    {
        Vector3D size{1, 1, 1};

        BoxCollider(Vector3D s = {1, 1, 1})
        {
            type = ColliderType::BOX;
            size = s;
        }

        Vector3D GetHalfExtent() const { return size * 0.5f; }
        float GetVolume() const { return size.x_ * size.y_ * size.z_; }
    };

    struct SphereCollider : public Collider
    {
        float radius = 1.0f;

        SphereCollider(float r = 1.0f)
        {
            type = ColliderType::SPHERE;
            radius = r;
        }

        float GetVolume() const { return (4.0f / 3.0f) * 3.14159f * radius * radius * radius; }
        float GetSurfaceArea() const { return 4.0f * 3.14159f * radius * radius; }
    };

    struct CapsuleCollider : public Collider
    {
        float radius = 0.5f;
        float height = 2.0f;

        CapsuleCollider(float r = 0.5f, float h = 2.0f)
        {
            type = ColliderType::CAPSULE;
            radius = r;
            height = h;
        }

        Vector3D GetBottom() const { return offset + Vector3D{0, -height * 0.5f, 0}; }
        Vector3D GetTop() const { return offset + Vector3D{0, height * 0.5f, 0}; }
        float GetVolume() const
        {
            float sphereVol = (4.0f / 3.0f) * 3.14159f * radius * radius * radius;
            float cylinderVol = 3.14159f * radius * radius * (height - 2.0f * radius);
            return sphereVol + cylinderVol;
        }
    };

    struct PlaneCollider : public Collider
    {
        Vector3D normal{0, 1, 0};

        PlaneCollider(Vector3D n = {0, 1, 0})
        {
            type = ColliderType::PLANE;
            normal = n;
            normal = Vector3D::Vector3Normalize(normal);
        }
    };

    // Información de contacto entre dos cuerpos
    struct CollisionContact
    {
        Vector3D contactPoint;           // Punto de contacto en el mundo
        Vector3D normal;                 // Normal de la superficie
        float penetrationDepth = 0.0f;   // Cuánto se solapan
        float restitution = 0.2f;        // Elasticidad combinada
        float friction = 0.5f;           // Fricción combinada
    };

    // Información de colisión
    struct CollisionInfo
    {
        void *bodyA = nullptr;          // Puntero a RigidBody A
        void *bodyB = nullptr;          // Puntero a RigidBody B
        Collider *colliderA = nullptr;  // Collidador A
        Collider *colliderB = nullptr;  // Collidador B
        
        std::vector<CollisionContact> contacts;

        bool IsValid() const
        {
            return bodyA != nullptr && bodyB != nullptr && !contacts.empty();
        }
    };
}
