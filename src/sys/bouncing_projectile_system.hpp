#pragma once

#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../Types/Vector3D.hpp"
#include "../physics/engine/CollisionEngine.hpp"
#include "../cmp/item.hpp"
#include "../cmp/physic.hpp"
#include "../cmp/colision.hpp"
#include "../cmp/render.hpp"
#include "../cmp/raycast.hpp"
#include "item_effect_system.hpp"
#include "raycastcollisionsystem.hpp"
#include <cmath>
#include <algorithm>
#include <limits>
#include <iostream>

namespace SYS
{
    struct BouncingProjectileSystem
    {
        RaycastCollisionSystem raycast_system;
        
        static Entity* create_bouncing_projectile(EntityManager &entityManager, 
                                                const CMP::Item &item,
                                                const Vector3D &start_position,
                                                const Vector3D &initial_direction,
                                                Entity* shooter = nullptr,
                                                NM::Modelo* model = nullptr)
        {
            auto *entity = entityManager.AddEntity();
            
            CMP::Item item_copy = item;
            item_copy.quantity = 1;
            
            if (shooter)
            {
                item_copy.shooter_id = shooter->id;
            }
            
            entityManager.item_comp.Add(entity, item_copy);
            
            CMP::physic physic_cmp = CMP::physic{
                .position = start_position,
                .axis_of_rotation = {0.0f, 1.0f, 0.0f},
                .speed = initial_direction * 40.0f,
                .acceleration = {0.0f, 0.0f, 0.0f},
                .force = {0.0f, 0.0f, 0.0f},
                .rotation = 0.0f,
                .friction = 0.0f,
                .mass = 1.0f,
                .maxSpeed = 40.0f
            };
            entityManager.physics_comp.Add(entity, physic_cmp);
            
            CMP::colision collision_cmp = CMP::colision{
                .collisionRadiusX = 0.7f,
                .collisionRadiusY = 0.7f,
                .collisionRadiusZ = 0.7f,
                .canCollide = true
            };
            entityManager.collision_comp.Add(entity, collision_cmp);
            
            
            if (model)
            {
                CMP::render render_cmp = CMP::render{
                    .model = model,
                    .scale = {0.5f, 0.5f, 0.5f},
                    .color = 0x64C8FFFF,
                    .position = start_position,
                    .axis_of_rotation = {0.0f, 1.0f, 0.0f},
                    .rotation = 0.0f
                };
                entityManager.render_comp.Add(entity, render_cmp);
            }
            
            return entity;
        }
        
        void update(EntityManager &entityManager, float delta_time, const PHX::CollisionEngine &collisionEngine)
        {
            std::vector<Entity*> projectiles_to_destroy;
            
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (en.HasComponentPair<CMP::Item, CMP::physic>())
                    {
                        CMP::Item *item = entityManager.item_comp.Get(&en);
                        CMP::physic *physics = entityManager.physics_comp.Get(&en);
                        
                        // Procesar proyectiles de tipo ENEMY_DEBUFF (Orbe Rebote Debuff), no un ID fijo obsoleto
                        if (item->type != CMP::ItemType::ENEMY_DEBUFF)
                        {
                            return;
                        }
                        
                        check_bouncing_collisions(entityManager, &en, physics, projectiles_to_destroy, collisionEngine);
                        
                        // Aplicar una pequeña fuerza hacia adelante para mantener el movimiento
                        float current_speed = std::sqrt(
                            physics->speed.x_ * physics->speed.x_ +
                            physics->speed.y_ * physics->speed.y_ +
                            physics->speed.z_ * physics->speed.z_
                        );
                        
                        if (current_speed < 30.0f) {
                            // Si la velocidad es baja, aplicar una fuerza hacia adelante
                            Vector3D forward_dir = {
                                physics->speed.x_ / std::max(current_speed, 0.1f),
                                physics->speed.y_ / std::max(current_speed, 0.1f),
                                physics->speed.z_ / std::max(current_speed, 0.1f)
                            };
                            physics->force.x_ += forward_dir.x_ * 10.0f;
                            physics->force.y_ += forward_dir.y_ * 10.0f;
                            physics->force.z_ += forward_dir.z_ * 10.0f;
                        }
                        
                        if (en.HasComponent<CMP::render>())
                        {
                            CMP::render *render = entityManager.render_comp.Get(&en);
                            render->position = physics->position;
                            
                            if (physics->speed.x_ != 0.0f || physics->speed.z_ != 0.0f)
                            {
                                render->rotation = std::atan2(physics->speed.x_, physics->speed.z_) * 180.0f / 3.14159f;
                            }
                        }
                        
                        // No resetear la fuerza a cero - dejar que el sistema de físicas la procese
                        
                        float max_distance_squared = 400000.0f;
                        float current_distance_squared = physics->position.x_ * physics->position.x_ + 
                                                         physics->position.y_ * physics->position.y_ + 
                                                         physics->position.z_ * physics->position.z_;
                        
                        if (current_distance_squared > max_distance_squared)
                        {
                            projectiles_to_destroy.push_back(&en);
                        }
                    }
                });
            
            for (Entity* projectile : projectiles_to_destroy)
            {
                destroy_projectile(entityManager, projectile);
            }
        }
        
    private:
        void check_bouncing_collisions(EntityManager &entityManager, Entity* projectile, CMP::physic* physics, std::vector<Entity*>& projectiles_to_destroy, const PHX::CollisionEngine &collisionEngine)
        {
            if (!projectile->HasComponentPair<CMP::physic, CMP::colision>())
            {
                return;
            }

            CMP::Item *item = entityManager.item_comp.Get(projectile);
            CMP::colision *projectile_collision = entityManager.collision_comp.Get(projectile);

            Entity* shooter = find_projectile_shooter(entityManager, projectile);

            bool collision_with_player = false;
            
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (en.id == projectile->id)
                    {
                        return;
                    }

                    if (shooter && en.id == shooter->id)
                    {
                        return;
                    }

                    if (en.HasComponentPair<CMP::physic, CMP::colision>() &&
                        !en.HasComponent<CMP::Item>())
                    {
                        CMP::physic *target_phys = entityManager.physics_comp.Get(&en);
                        CMP::colision *target_collision = entityManager.collision_comp.Get(&en);

                        PHX::CollisionBodyView projectileView{.body = physics, .collider = projectile_collision};
                        PHX::CollisionBodyView targetView{.body = target_phys, .collider = target_collision};
                        
                        if (collisionEngine.TestCollision(projectileView, targetView))
                        {
                            collision_with_player = true;
                                                      
                            std::cout << "COLISION CON ORBE REBOTE - Desactivando colisión del proyectil\n";
                            
                            std::cout << "COLISION CON ORBE REBOTE - Desactivando colisión del proyectil\n";
                            
                            // Desactivar colisión del proyectil inmediatamente para evitar empujes múltiples
                            if (projectile_collision)
                            {
                                projectile_collision->canCollide = false;
                            }
                            
                            if (item)
                            {
                                SYS::ItemEffectSystem::apply_debuff_effect(entityManager, &en, *item);
                            }
                            
                            projectiles_to_destroy.push_back(projectile);
                        }
                    }
                });

            if (!collision_with_player)
            {
                check_environment_collisions(entityManager, projectile, physics);
            }
        }
        
        void check_environment_collisions(EntityManager &entityManager, Entity* projectile, CMP::physic* physics)
        {
            if (!physics) return;
            
            CMP::RaycastRequest ray_request;
            ray_request.origin = physics->position;
            
            float speed_magnitude = std::sqrt(
                physics->speed.x_ * physics->speed.x_ +
                physics->speed.y_ * physics->speed.y_ +
                physics->speed.z_ * physics->speed.z_
            );
            
            if (speed_magnitude < 0.1f) return;
            
            ray_request.direction = {
                physics->speed.x_ / speed_magnitude,
                physics->speed.y_ / speed_magnitude,
                physics->speed.z_ / speed_magnitude
            };
            
            ray_request.maxDistance = 2.0f;
            ray_request.ignoreEntityId = -1;
            ray_request.checkTerrain = true;
            ray_request.calculateReflection = true;
            ray_request.calculateRefraction = false;
            
            CMP::RaycastHit hit = raycast_system.raycast(ray_request, entityManager);
            
            if (hit.hit && hit.distance < 1.5f)
            {
                bounce_projectile(physics, hit);
            }
        }
        
        void bounce_projectile(CMP::physic* physics, const CMP::RaycastHit& hit)
        {
            if (!physics) return;
            
            float speed_magnitude = std::sqrt(
                physics->speed.x_ * physics->speed.x_ +
                physics->speed.y_ * physics->speed.y_ +
                physics->speed.z_ * physics->speed.z_
            );
            
            if (speed_magnitude < 0.1f) return;
            
            Vector3D incoming_dir = {
                physics->speed.x_ / speed_magnitude,
                physics->speed.y_ / speed_magnitude,
                physics->speed.z_ / speed_magnitude
            };
            
            float dot_product = incoming_dir.x_ * hit.normal.x_ + 
                               incoming_dir.y_ * hit.normal.y_ + 
                               incoming_dir.z_ * hit.normal.z_;
            
            Vector3D reflected_dir = {
                incoming_dir.x_ - 2.0f * dot_product * hit.normal.x_,
                incoming_dir.y_ - 2.0f * dot_product * hit.normal.y_,
                incoming_dir.z_ - 2.0f * dot_product * hit.normal.z_
            };
            
            float reflected_magnitude = std::sqrt(
                reflected_dir.x_ * reflected_dir.x_ +
                reflected_dir.y_ * reflected_dir.y_ +
                reflected_dir.z_ * reflected_dir.z_
            );
            
            if (reflected_magnitude > 0.001f)
            {
                reflected_dir.x_ /= reflected_magnitude;
                reflected_dir.y_ /= reflected_magnitude;
                reflected_dir.z_ /= reflected_magnitude;
            }
            
            float bounce_factor = 0.8f;
            physics->speed.x_ = reflected_dir.x_ * speed_magnitude * bounce_factor;
            physics->speed.y_ = reflected_dir.y_ * speed_magnitude * bounce_factor;
            physics->speed.z_ = reflected_dir.z_ * speed_magnitude * bounce_factor;
            
            physics->position.x_ += hit.normal.x_ * 0.2f;
            physics->position.y_ += hit.normal.y_ * 0.2f;
            physics->position.z_ += hit.normal.z_ * 0.2f;
        }
        
        Entity* find_projectile_shooter(EntityManager &entityManager, Entity* projectile)
        {
            if (!projectile->HasComponent<CMP::Item>())
            {
                return nullptr;
            }
            
            CMP::Item *item = entityManager.item_comp.Get(projectile);
            
            if (!item)
            {
                return nullptr;
            }
            
            Entity* shooter = nullptr;
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (en.id == item->shooter_id)
                    {
                        shooter = &en;
                    }
                });
            
            return shooter;
        }
        
        static void destroy_projectile(EntityManager &entityManager, Entity* projectile)
        {
            if (!projectile) return;
            
            if (projectile->HasComponent<CMP::Item>())
                entityManager.item_comp.Remove(projectile);
            if (projectile->HasComponent<CMP::physic>())
                entityManager.physics_comp.Remove(projectile);
            if (projectile->HasComponent<CMP::colision>())
                entityManager.collision_comp.Remove(projectile);
            if (projectile->HasComponent<CMP::render>())
                entityManager.render_comp.Remove(projectile);
            
            entityManager.RemoveEntity(projectile);
        }
    };
}