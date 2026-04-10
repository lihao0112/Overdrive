#pragma once

#include "../cmp/raycast.hpp"
#include "../physics/engine/RaycastEngine.hpp"

struct EntityManager;
struct Entity;

namespace NM{
    struct Render;
    struct NeverMind;
}

namespace SYS{
    // Sistema de raycast para colisión del coche con obstáculos
    struct RaycastCollisionSystem
    {
        bool showRaycast{false};  // Para visualizar raycast
        bool isColliding{false}; // Estado de colisión detectado por raycast
        float collisionDistance{0.0f}; // Distancia a la colisión
        PHX::RaycastEngine engine;
        CMP::RaycastRequest lastRayRequest;  // Guardar último raycast
        CMP::RaycastHit lastRayHit;          // Guardar último resultado

        void updateRaycast(Entity* playerEntity, EntityManager& entityManager);
        void renderRaycast(NM::NeverMind* render = nullptr);
        void toggleVisualization() { showRaycast = !showRaycast; }

        // Método de raycast - movido desde PhysicSystem
        CMP::RaycastHit raycast(const CMP::RaycastRequest& request, EntityManager& entityManager) const;
    };
}
