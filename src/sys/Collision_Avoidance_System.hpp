#pragma once

struct EntityManager;
struct Entity;

namespace NM{
    struct Render;
    struct NeverMind;
}

namespace SYS {
    struct Collision_Avoidance_System{
        void update ( EntityManager& EM );
        //void future_Collision();
    };
}