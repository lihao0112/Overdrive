#pragma once

#include "../../../../../../Types/Vector3D.hpp"
#include "../../../../../../Types/Vector2.hpp"

namespace NM {
    struct vertex {

        vertex() = default;
        vertex( Vector3D normal, Vector3D position, Vector2D texture_Coords ) :
            normal_( normal ), position_( position ), texture_Coords_( texture_Coords ) {}

        Vector3D normal_, position_; 
        Vector2D texture_Coords_;
    };
}