#pragma once

#include "../../Types/Vector3D.hpp"
#include "../../cmp/colision.hpp"
#include "../../cmp/physic.hpp"

#include <vector>

namespace PHX
{
    struct PhysicsBodyView
    {
        CMP::physic *body = nullptr;
        CMP::colision *collision = nullptr;
    };

    class VehiclePhysicsEngine
    {
    public:
        void Step(const std::vector<PhysicsBodyView> &bodies, float deltaTime) const;

    private:
        void IntegrateRotation(CMP::physic &body, float deltaTime) const;
        void IntegrateMovement(CMP::physic &body, CMP::colision *collision, float deltaTime) const;
    };
}
