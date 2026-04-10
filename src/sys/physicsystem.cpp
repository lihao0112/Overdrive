#include "physicsystem.hpp"
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../cmp/item.hpp"
#include <vector>

namespace SYS
{
    void PhysicSystem::update(EntityManager &entityManager, float deltaTime)
    {
        std::vector<PHX::PhysicsBodyView> vehicleBodies;
        std::vector<PHX::PhysicsBodyView> projectileBodies;
        vehicleBodies.reserve(256);
        projectileBodies.reserve(256);
        float dt = deltaTime;

        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponent<CMP::physic>())
                {
                    CMP::physic *phys = entityManager.physics_comp.Get(&en);
                    CMP::colision *collision = en.HasComponent<CMP::colision>()
                        ? entityManager.collision_comp.Get(&en)
                        : nullptr;

                    PHX::PhysicsBodyView bodyView{.body = phys, .collision = collision};
                    
                    float mag = static_cast<float>(sqrt(phys->speed.x_ * phys->speed.x_ + phys->speed.z_ * phys->speed.z_));

                    float rad = Math::MATH_DEG2RAD * phys->rotation;

                    phys->dir = {static_cast<float>(sin(rad)), 0, static_cast<float>(cos(rad))};
                    Vector3D &dir = phys->dir;
                    Vector3D right = {dir.z_, 0, -dir.x_};

                    // Efecto de EMP: desactiva la aceleración durante 5 segundos
                    if (en.HasComponent<CMP::ItemEffectComponent>())
                    {
                        auto* effect = entityManager.item_effect_comp.Get(&en);

                        if (effect->engine_disabled)
                        {
                            phys->moveForce = 0.0f;
                        }
                    }
                    
                    // En Physicsystem.cpp -> movement()
                    bool is_spinning = false;
                    if (en.HasComponent<CMP::ItemEffectComponent>()) {
                        if (entityManager.item_effect_comp.Get(&en)->is_immobilized) {
                            is_spinning = true;
                        }
                    }

                    if (is_spinning) {
                        // Hace que el coche gire 500 grados por segundo (trompo)
                        phys->rotation += 500.0f * dt; 
                    }
                    
                    // Sistema de Nitro: aplicar impulso de fuerza con patada inicial
                    float effectiveMoveForce = phys->moveForce;
                    float nitroImpulse = 0.f;
                    
                    if (phys->nitroActive && phys->nitroAmount > 0.f)
                    {
                        // Aplicar fuerza adicional de nitro (impulso)
                        nitroImpulse = phys->nitroForce * dt;
                        
                        // Patada inicial extra en el primer frame de activación
                        if (phys->nitroJustActivated)
                        {
                            nitroImpulse += phys->nitroInitialKick * dt;
                            phys->nitroJustActivated = false; // Solo una vez
                        }
                        
                        // El nitro también aumenta la fuerza base un poco
                        effectiveMoveForce *= 1.3f; // Aumentado de 1.2f a 1.3f
                    }

                    phys->force.x_ += effectiveMoveForce * dir.x_;
                    phys->force.z_ += effectiveMoveForce * dir.z_;

                    // Descomponer velocidad
                    float forward = phys->speed.x_ * dir.x_ + phys->speed.z_ * dir.z_;
                    float lateral = phys->speed.x_ * right.x_ + phys->speed.z_ * right.z_;

                    // Detectar si es un proyectil (tiene Item component)
                    if (en.HasComponent<CMP::Item>())
                    {
                        projectileBodies.push_back(bodyView);
                    }
                    else
                    {
                        vehicleBodies.push_back(bodyView);
                    }
                }
            });

        // Procesar vehículos con el motor de vehículos
        vehicleEngine.Step(vehicleBodies, deltaTime);

        // Procesar proyectiles con el motor de proyectiles
        projectileEngine.Step(projectileBodies, deltaTime);
    }
}