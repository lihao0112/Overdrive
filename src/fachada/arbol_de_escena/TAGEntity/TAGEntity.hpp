#pragma once

#include <glm/ext/matrix_float4x4.hpp>

namespace TAG {
    struct Entity{
        Entity() = default;
        virtual void draw( glm::mat4 );
    };
}