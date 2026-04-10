#pragma once

#include "../Types/Vector3D.hpp"

namespace CMP
{
    struct physic
    {
        Vector3D position, axis_of_rotation, speed, acceleration, force, dir { 0, 0, 0};
        float rotation, rotationDelta{ 0.f }, friction, lateralFriction{ 0.4f }, steerStrength{ 0.8f },
         mass, maxSpeed, moveForce{ .0f };

        // Estados de movimiento avanzado
        bool brake{false};
        bool jumping{false};
        bool nitroActive{false};        // Reemplaza boosting para sistema tipo Asphalt
        bool drifting{false};
        
        // Temporizadores
        float jumpTimer{0.f};
        float driftTimer{0.f};
        
        // Sistema de Nitro (tipo Asphalt)
        float nitroAmount{1.0f};        // 0.0 - 1.0 (0-100%)
        float nitroForce{42.0f};        // Fuerza del impulso de nitro (ajustada para mejor control)
        float nitroRegenRate{0.4f};     // Tasa de regeneración por segundo al derrapar
        float nitroConsumptionRate{0.9f}; // Tasa de consumo por segundo cuando activo
        float nitroInitialKick{18.0f};  // Impulso extra inicial más contenido
        bool nitroJustActivated{false}; // Indica si el nitro se acaba de activar
        float nitroKickCooldown{0.0f};  // Tiempo desde que se soltó el nitro (para evitar spam de kick)
        
        // Variables de control
        float driftAngle{0.f};
        float jumpHeight{0.f};
        float turnSpeed{1.0f};          // Sensibilidad de giro
        float turnInertia{0.2f};        // Inercia al soltar el giro
        float currentTurn{0.f};         // Giro actual con inercia
        
        // Derrape
        float driftBoostAccumulator{0.f}; // Acumulador para boost de derrape
        float nitroBoostAccumulated{0.f}; // Nitro acumulado por derrape (para boost al soltar)

        // Buffs
        int speed_booster_stacks = 0;
        float base_max_speed = 0.0f;

        // Desvio automatico al chocar contra muros
        float wallDeflectTimer{0.0f};
        float wallDeflectDuration{0.0f};
        float wallDeflectSpeed{0.0f};
        Vector3D wallDeflectDir{0.0f, 0.0f, 0.0f};
    };
} // namespace CMP
