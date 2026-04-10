#pragma once

#include "../Types/Vector3D.hpp"

namespace CMP {
    struct collision_avoidance {
        Vector3D avoid_position { 0, 0, 0 }, target_speed { 0, 0, 0 };
        
        // Utilizado para el calculo de la posible colision futura
        float colide_distance { 20.f }, 
        // Distancia entre el target y la entidad
        distance;
        
        bool evade { false };
        float evade_side { 0.f }; // -1 izquierda, +1 derecha
        bool targetSideOnly { false }; // Detectado en banda lateral, sin cono frontal
        float aggression { 1.0f }; // >1 adelanta antes y con mas fuerza
        float catchupBias { 1.0f }; // >1 recorta mas distancia cuando va detras
        float lateralMemory { 0.f }; // Memoria de direccion lateral para evitar zig-zag
        float cruiseSide { 0.f }; // Preferencia de circulación base: -1 izq, +1 der
        int overtakeLockFrames { 0 }; // Mantener lado de adelantamiento durante N frames
        int yieldFrames { 0 }; // Ceder paso temporalmente antes de volver a adelantar
        
        // Lógica de impaciencia para forzar adelantamientos
        float patienceTimer { 0.f }; // Tiempo acumulado detrás de otro vehículo
        float impatienceThreshold { 3.0f }; // Umbral para forzar adelantamiento (segundos)
        float maxPatience { 5.0f }; // Tiempo máximo de paciencia
    };
}