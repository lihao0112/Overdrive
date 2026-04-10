#pragma once

struct EntityManager;
struct Entity;

namespace SYS
{
    struct AnimationSystem
    {
        void update(EntityManager &entityManager);
        void setRotation(EntityManager &entityManager);
    };
} // namespace SYS