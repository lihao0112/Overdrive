#pragma once

struct EntityManager;
struct Entity;


namespace SYS{
    struct PreRenderSystem{
        void update(EntityManager& entityManager);
    };
}