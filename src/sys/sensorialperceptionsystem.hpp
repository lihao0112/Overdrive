#pragma once

#include "../fachada/NeverMind.hpp"

struct EntityManager;
struct Entity;

namespace CMP
{
    struct percepcion_sensorial;
}

namespace SYS
{
    struct SensorialPerSystem
    {
        void update(EntityManager &entityManager);

        void vista(EntityManager &entityManager, Entity *e, CMP::percepcion_sensorial &sen);
        void contains(Entity *e, CMP::percepcion_sensorial &sen, EntityManager &entityManager);

    };
} // namespace SYS
