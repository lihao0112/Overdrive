#pragma once

#include "../Types/Vector3D.hpp"

namespace CMP
{
    struct colision
    {
        // Datos de colisión (rectángulo AABB)
        float collisionRadiusX{0.5f}; // Mitad del ancho (X) del rectángulo de colisión
        float collisionRadiusY{1.0f}; // Mitad de la altura (Y) del rectángulo de colisión
        float collisionRadiusZ{0.5f}; // Mitad de la profundidad (Z) del rectángulo de colisión
        Vector3D colliderOffset{0.f, 0.f, 0.f}; // Offset local del centro del hitbox (x=right, z=forward)
        bool canCollide{true};        // ¿Puede colisionar?
        bool isStatic{false};         // ¿Es un collider estático? (solo empuja al dinámico)
        float groundHeight{0.0f};
    };
} // namespace CMP
