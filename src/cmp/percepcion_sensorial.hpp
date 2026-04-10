#pragma once

#include "../Types/Vector3D.hpp"

namespace CMP {
    struct percepcion_sensorial {
        float 
        campoVision { 20.f } /* Es el angulo que es capaz de ver */,
        longitud { 100.f } /* Que tan lejos es capaz de ver */
        ;

        Vector3D 
        punto1 { 0, 0, 0},
        punto2 { 0, 0, 0},
        punto3 { 0, 0, 0};

        int color = 0xFF0000FF;

    };
}