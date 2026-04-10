#include "utils.hpp"

#include <cmath>

namespace utilities {
    void utils::calculate_direction 
    ( const Vector3D& Entitie_Position, const Vector3D& position2, const float& rotation , Vector3D& vectorial, float& scalar ) {
        float rotRad = rotation * Math::MATH_PI / 180.0f;
                    Vector3D forward = {static_cast<float>(sin(rotRad)), 
                                        0,
                                        static_cast<float>(cos(rotRad))}; // esto era el problema, no estaba en radianes
        
        Vector3D CN /*vector direccion entre el coche y el nodo*/ = position2 - Entitie_Position;
        CN.y_ = 0;

        vectorial = forward * Vector3D::Vector3Normalize(CN);
        scalar = Vector3D::dot(forward, CN);
    }

    void utils::if_rotate 
    ( const Vector3D& vectorial, const float& scalar , const float& epsilon, float& rotationDelta, float& moveForce ) {
        if (scalar > 0)
        {
            if (vectorial.y_ > epsilon)
            {
                rotationDelta = 1;
            }
            else if (vectorial.y_ < -epsilon)
            {
                rotationDelta = -1;
            }
            else
                rotationDelta = 0;

            moveForce = 200.f;
        }
        else if (scalar < 0)
        {
            if (vectorial.y_ > 0.01f || vectorial.y_ < -0.01f)
            {
                rotationDelta = -1;
            }
            else
                rotationDelta = 0;

            moveForce = -200.f;
        }
    }
}