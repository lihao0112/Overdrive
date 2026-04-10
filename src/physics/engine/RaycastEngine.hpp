#pragma once

#include "../../cmp/colision.hpp"
#include "../../cmp/physic.hpp"
#include "../../cmp/raycast.hpp"

#include <vector>

namespace PHX
{
    struct RaycastBodyView
    {
        CMP::physic *body = nullptr;
        CMP::colision *collider = nullptr;
        int entityId = -1;
    };

    class RaycastEngine
    {
    public:
        CMP::RaycastHit Cast(const CMP::RaycastRequest &request, const std::vector<RaycastBodyView> &bodies) const;
    };
}
