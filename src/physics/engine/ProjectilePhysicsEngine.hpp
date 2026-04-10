#pragma once

#include "../../cmp/physic.hpp"
#include "../../cmp/colision.hpp"
#include <vector>

namespace PHX
{
    struct PhysicsBodyView;

    class ProjectilePhysicsEngine
    {
    public:
        // Parámetros de física para proyectiles
        static constexpr float kGravity = -9.8f;
        static constexpr float kMinMass = 0.0001f;

        void Step(const std::vector<PhysicsBodyView> &bodies, float deltaTime) const;

    private:
        void IntegrateMovement(CMP::physic &body, CMP::colision *collision, float deltaTime) const;
    };
}
