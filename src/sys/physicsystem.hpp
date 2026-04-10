#pragma once

#include "../physics/engine/VehiclePhysicsEngine.hpp"
#include "../physics/engine/ProjectilePhysicsEngine.hpp"
#include <vector>

struct EntityManager;
struct Entity;

namespace SYS{
    struct PhysicSystem{
        PHX::VehiclePhysicsEngine vehicleEngine;
        PHX::ProjectilePhysicsEngine projectileEngine;

        void update(EntityManager& entityManager, float deltaTime);
    };
}
