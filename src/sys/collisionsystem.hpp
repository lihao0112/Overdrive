#pragma once

#include "../physics/engine/CollisionEngine.hpp"
#include <vector>

struct EntityManager;
struct Entity;

namespace NM{
    struct Render;
    struct NeverMind;
}

namespace SYS{
    struct CollisionSystem
    {
        bool showHitboxes{false};
        PHX::CollisionEngine engine;

        void update(EntityManager& entityManager);
        void resolveCollisions(EntityManager& entityManager);
        void renderHitboxes(EntityManager& entityManager, NM::NeverMind* render = nullptr);
        void toggleVisualization() { showHitboxes = !showHitboxes; }
    };
}
