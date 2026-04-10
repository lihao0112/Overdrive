#pragma once

#include "../Types/Vector3D.hpp"

namespace utilities {
    struct utils {
        static void calculate_direction 
        ( const Vector3D& Entitie_Position, const Vector3D& position2, const float& rotation , Vector3D& vectorial, float& scalar );
    
        static void if_rotate
        ( const Vector3D& vectorial, const float& scalar , const float& epsilon, float& rotationDelta, float& moveForce );
        
    };
}