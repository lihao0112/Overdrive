#pragma once

#include "../../cmp/colision.hpp"
#include "../../cmp/physic.hpp"

#include <vector>

namespace PHX
{
    struct CollisionBodyView
    {
        CMP::physic *body = nullptr;
        CMP::colision *collider = nullptr;
    };

    class CollisionEngine
    {
    public:
        void Step(const std::vector<CollisionBodyView> &bodies) const;
        
        // Test simple collision between two bodies without resolution
        bool TestCollision(const CollisionBodyView &a, const CollisionBodyView &b) const;

    private:
        bool CheckOverlapOBB(const CollisionBodyView &a, const CollisionBodyView &b, float &normalX, float &normalZ, float &overlap) const;
        void ResolvePenetration(CollisionBodyView &a, CollisionBodyView &b, float normalX, float normalZ, float overlap) const;
    };
}
