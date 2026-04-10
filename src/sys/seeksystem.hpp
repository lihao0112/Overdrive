#pragma once

struct EntityManager;
struct Entity;

namespace CMP
{
    struct waypoint;
}

namespace SYS
{
    struct SeekSystem
    {
        void update(EntityManager &entityManager);
    };
} // namespace SYS