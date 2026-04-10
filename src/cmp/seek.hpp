#pragma once

#include "../Types/Vector3D.hpp"

namespace CMP {
    struct seek {
        Vector3D seekPosition;
        float anguloAceptado { 20.f };//hacer que sea una variable global
    };
}