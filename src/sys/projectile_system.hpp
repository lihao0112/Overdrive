#pragma once

#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../Types/Vector3D.hpp"
#include "../physics/engine/CollisionEngine.hpp"
#include "../cmp/item.hpp"
#include "../cmp/physic.hpp"
#include "../cmp/colision.hpp"
#include "../cmp/percepcion_sensorial.hpp"
#include "../cmp/render.hpp"
#include "../cmp/waypoint.hpp"
#include "../cmp/input.hpp"
#include "../cmp/inventory.hpp"
#include "item_effect_system.hpp"
#include <cmath>
#include <algorithm>
#include <limits>
#include <iostream>

namespace SYS
{
    struct ProjectileSystem
    {
        // Registro de impactos para sincronización de red
        struct ProjectileImpact {
            Entity* projectile;
            Entity* target;
            Vector3D hitPosition;
        };
        static std::vector<ProjectileImpact> recentImpacts;

        // Limpiar registro de impactos (llamar al inicio de cada frame)
        static void clearRecentImpacts() {
            recentImpacts.clear();
        }
        // Crear un proyectil para un item de ataque
        static Entity* create_projectile(EntityManager &entityManager, 
                                        const CMP::Item &item,
                                        const Vector3D &start_position,
                                        const Vector3D &initial_direction,
                                        Entity* shooter = nullptr,
                                        NM::Modelo* model = nullptr)
        {
            auto *entity = entityManager.AddEntity();
            
            // Componente de item (copia del item original)
            CMP::Item item_copy = item;
            item_copy.quantity = 1;
            
            // Almacenar el ID del lanzador si se proporciona
            if (shooter)
            {
                item_copy.shooter_id = shooter->id;
            }
            
            entityManager.item_comp.Add(entity, item_copy);
            
            // Componente de física - PARÁMETROS OPTIMIZADOS PARA CARRERAS
            float base_speed = 60.0f; // Aumentado para alcanzar coches rápidos
            if (item.id == 2) base_speed = 70.0f;   // Misil Paralizante - más rápido
            if (item.id == 4 || item.id == 8) base_speed = 0.0f;    // Jabón y TNT - no tienen velocidad
            if (item.id == 5) base_speed = 5.0f;      // mucho más lento

            
            CMP::physic physic_cmp = CMP::physic{
                .position = start_position,
                .axis_of_rotation = {0.0f, 1.0f, 0.0f},
                .speed = initial_direction * base_speed,
                .acceleration = {0.0f, 0.0f, 0.0f},
                .force = {0.0f, 0.0f, 0.0f},
                .rotation = 0.0f,
                .friction = 0.03f,  // Reducido para mejor maniobrabilidad
                .mass = 0.2f,       // Más ligero para mejor aceleración
                .maxSpeed = (item.id == 5) ? 15.0f : 80.0f   // Mayor velocidad máxima para carreras
            };
            entityManager.physics_comp.Add(entity, physic_cmp);
            
            // Componente de colisión - RADIO REDUCIDO
            CMP::colision collision_cmp = CMP::colision{
                .collisionRadiusX = 0.8f,  // Reducido de 1.5 a 0.8
                .collisionRadiusY = 0.8f,
                .collisionRadiusZ = 0.8f,
                .canCollide = true
            };
            entityManager.collision_comp.Add(entity, collision_cmp);
            
            // Componente de render si se proporciona un modelo
            if (model)
            {
                CMP::render render_cmp = CMP::render{
                    .model = model,
                    .scale = {0.4f, 0.4f, 0.4f},
                    .color = 0xFFFF3232, // ARGB: A=255, R=255, G=50, B=50
                    .position = start_position,
                    .axis_of_rotation = {0.0f, 1.0f, 0.0f},
                    .rotation = 0.0f
                };
                entityManager.render_comp.Add(entity, render_cmp);
            }
            
            return entity;
        }
        
        // Encontrar el waypoint más cercano a una posición (versión para entidades individuales)
        static Entity* find_closest_waypoint(EntityManager &entityManager, const Vector3D &position)
        {
            Entity* closest = nullptr;
            float closest_distance = std::numeric_limits<float>::max();
            
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (en.HasComponent<CMP::waypoint>())
                    {
                        CMP::waypoint *wp = entityManager.waypoint_comp.Get(&en);
                        if (wp)
                        {
                            float dx = position.x_ - wp->position.x_;
                            float dy = position.y_ - wp->position.y_;
                            float dz = position.z_ - wp->position.z_;
                            float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
                            
                            if (distance < closest_distance)
                            {
                                closest_distance = distance;
                                closest = &en;
                            }
                        }
                    }
                });
            
            return closest;
        }
        
        // Encontrar el waypoint más cercano desde un ComponentGroup (para mapas procedurales)
        static CMP::waypoint* find_closest_waypoint_from_group(EntityManager &entityManager, 
                                                              ComponentGroup &waypointsGroup, 
                                                              const Vector3D &position)
        {
            if (waypointsGroup.components.empty())
            {
                return nullptr;
            }
            
            CMP::waypoint* closest = nullptr;
            float closest_distance = std::numeric_limits<float>::max();
            
            for (EcsTypes::key_type &wpKey : waypointsGroup.components)
            {
                CMP::waypoint *wp = entityManager.waypoint_comp.GetByKey(wpKey);
                if (wp)
                {
                    float dx = position.x_ - wp->position.x_;
                    float dy = position.y_ - wp->position.y_;
                    float dz = position.z_ - wp->position.z_;
                    float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
                    
                    if (distance < closest_distance)
                    {
                        closest_distance = distance;
                        closest = wp;
                    }
                }
            }
            
            return closest;
        }
        
        // Mover proyectil hacia un waypoint
        static void move_toward_waypoint(EntityManager &entityManager, Entity* projectile, Entity* waypoint_entity, float delta_time)
        {
            if (!projectile->HasComponent<CMP::physic>() || !waypoint_entity->HasComponent<CMP::waypoint>())
            {
                return;
            }
            
            CMP::physic *projectile_physics = entityManager.physics_comp.Get(projectile);
            CMP::waypoint *wp = entityManager.waypoint_comp.Get(waypoint_entity);
            
            // Calcular dirección hacia el waypoint
            Vector3D direction = {
                wp->position.x_ - projectile_physics->position.x_,
                wp->position.y_ - projectile_physics->position.y_,
                wp->position.z_ - projectile_physics->position.z_
            };
            
            // Normalizar la dirección
            float length = std::sqrt(direction.x_ * direction.x_ + 
                                    direction.y_ * direction.y_ + 
                                    direction.z_ * direction.z_);
            
            if (length > 0.0f)
            {
                direction.x_ /= length;
                direction.y_ /= length;
                direction.z_ /= length;
                
                // Aplicar fuerza en dirección al waypoint
                float strength = 40.0f;
                projectile_physics->force.x_ += direction.x_ * strength;
                projectile_physics->force.y_ += direction.y_ * strength;
                projectile_physics->force.z_ += direction.z_ * strength;
            }
        }

        // Aplicar física básica al proyectil
        static void apply_basic_physics(CMP::physic* physics, float delta_time)
        {
            if (!physics) return;
            
            // Aplicar fuerza a la aceleración (F = m*a => a = F/m)
            physics->acceleration.x_ = physics->force.x_ / physics->mass;
            physics->acceleration.y_ = physics->force.y_ / physics->mass;
            physics->acceleration.z_ = physics->force.z_ / physics->mass;
            
            // Aplicar aceleración a la velocidad (v = v0 + a*t)
            physics->speed.x_ += physics->acceleration.x_ * delta_time;
            physics->speed.y_ += physics->acceleration.y_ * delta_time;
            physics->speed.z_ += physics->acceleration.z_ * delta_time;
            
            // Aplicar fricción
            physics->speed.x_ *= (1.0f - physics->friction * delta_time);
            physics->speed.y_ *= (1.0f - physics->friction * delta_time);
            physics->speed.z_ *= (1.0f - physics->friction * delta_time);
            
            // Aplicar velocidad a la posición (p = p0 + v*t)
            physics->position.x_ += physics->speed.x_ * delta_time;
            physics->position.y_ += physics->speed.y_ * delta_time;
            physics->position.z_ += physics->speed.z_ * delta_time;
            
            // Limitar velocidad máxima
            float current_speed = std::sqrt(
                physics->speed.x_ * physics->speed.x_ +
                physics->speed.y_ * physics->speed.y_ +
                physics->speed.z_ * physics->speed.z_
            );
            
            if (current_speed > physics->maxSpeed)
            {
                float scale = physics->maxSpeed / current_speed;
                physics->speed.x_ *= scale;
                physics->speed.y_ *= scale;
                physics->speed.z_ *= scale;
            }
        }

        // Destruir un proyectil
        static void destroy_projectile(EntityManager &entityManager, Entity* projectile)
        {
            if (!projectile) return;
            
            // Remover todos los componentes
            if (projectile->HasComponent<CMP::Item>())
                entityManager.item_comp.Remove(projectile);
            if (projectile->HasComponent<CMP::physic>())
                entityManager.physics_comp.Remove(projectile);
            if (projectile->HasComponent<CMP::colision>())
                entityManager.collision_comp.Remove(projectile);
            if (projectile->HasComponent<CMP::percepcion_sensorial>())
                entityManager.sensorial_perception_comp.Remove(projectile);
            if (projectile->HasComponent<CMP::render>())
                entityManager.render_comp.Remove(projectile);
            
            // Destruir la entidad
            entityManager.RemoveEntity(projectile);
        }
        
        // Actualizar proyectiles (movimiento y detección) - Versión para mapas con waypoints como entidades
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
                        
                        if (item->id == 4) 
                        {
                            // El jabón no busca waypoints ni persigue
                            // Saltamos directamente a aplicar física (para que le afecte la gravedad si cae)
                            apply_basic_physics(physics, delta_time);
                            
                            if (check_collisions(entityManager, &en, collisionEngine))
                            {
                                projectiles_to_destroy.push_back(&en);
                            }
                        }    

                        else if (item->id == 7) 
                        {
                            item->active_time += delta_time;

                            if (item->active_time >= item->duration)
                            {
                                projectiles_to_destroy.push_back(&en);
                                return;
                            }

                            // 🔥 IMPORTANTE: aplicar física aunque no se mueva
                            apply_basic_physics(physics, delta_time);

                            // 🔥 luego detectar contacto
                            if (check_collisions(entityManager, &en, collisionEngine))
                            {
                                projectiles_to_destroy.push_back(&en);
                                return;
                            }
                        }

                        else if (item->id == 8) 
                        {
                            item->active_time += delta_time;

                            if (item->active_time >= item->duration)
                            {
                                projectiles_to_destroy.push_back(&en);
                                return;
                            }

                            if (check_collisions(entityManager, &en, collisionEngine))
                            {
                                projectiles_to_destroy.push_back(&en);
                                return;
                            }
                        }

                        else{
                            // Solo procesar items de tipo ATTACK que sean proyectiles
                            if (item->type != CMP::ItemType::ATTACK)
                            {
                                return;
                            }
                            
                            // Buscar waypoint más cercano
                            Entity* closest_waypoint = find_closest_waypoint(entityManager, physics->position);
                            
                            if (closest_waypoint)
                            {
                                // Moverse hacia el waypoint
                                move_toward_waypoint(entityManager, &en, closest_waypoint, delta_time);
                            }
                            
                            // Buscar jugador más cercano (si hay waypoint alcanzado o cerca)
                            Entity* target = find_closest_target(entityManager, &en);
                            
                            if (target)
                            {
                                // Perseguir al objetivo
                                pursue_target(entityManager, &en, target, delta_time);
                            }
                            else if (!closest_waypoint)
                            {
                                // Movimiento básico hacia adelante si no hay waypoint ni objetivo
                                move_forward(physics, delta_time);
                            }
                            
                            // Aplicar física básica
                            apply_basic_physics(physics, delta_time);
                            
                            // Actualizar posición de render si existe
                            if (en.HasComponent<CMP::render>())
                            {
                                CMP::render *render = entityManager.render_comp.Get(&en);
                                render->position = physics->position;
                                
                                // Rotar el proyectil para que mire hacia su dirección
                                if (physics->speed.x_ != 0.0f || physics->speed.z_ != 0.0f)
                                {
                                    render->rotation = std::atan2(physics->speed.x_, physics->speed.z_) * 180.0f / 3.14159f;
                                }
                            }
                            
                            // Verificar colisiones
                            if (check_collisions(entityManager, &en, collisionEngine))
                            {
                                // Marcar para destrucción si hubo colisión
                                projectiles_to_destroy.push_back(&en);
                            }
                            
                            // Resetear fuerza para el siguiente frame
                            physics->force = {0.0f, 0.0f, 0.0f};
                            
                            // Marcar para destrucción si está muy lejos (distancia máxima de 500 unidades)
                            float max_distance_squared = 250000.0f; // 500^2
                            float current_distance_squared = physics->position.x_ * physics->position.x_ + 
                                                            physics->position.y_ * physics->position.y_ + 
                                                            physics->position.z_ * physics->position.z_;
                            
                            if (current_distance_squared > max_distance_squared)
                            {
                                projectiles_to_destroy.push_back(&en);
                            }
                        }
                    }
                });
            
            // Destruir proyectiles marcados
            for (Entity* projectile : projectiles_to_destroy)
            {
                destroy_projectile(entityManager, projectile);
            }
        }
        
        // Actualizar proyectiles para mapas procedurales (versión simplificada sin dependencia de waypoints)
        void update_procedural(EntityManager &entityManager, ComponentGroup &waypointsGroup, float delta_time, const PHX::CollisionEngine &collisionEngine)
        {
            std::vector<Entity*> projectiles_to_destroy;
            
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (en.HasComponentPair<CMP::Item, CMP::physic>())
                    {
                        CMP::Item *item = entityManager.item_comp.Get(&en);
                        CMP::physic *physics = entityManager.physics_comp.Get(&en);


                        // Solo procesar items de tipo ATTACK que sean proyectiles
                        if (item->type != CMP::ItemType::ATTACK)
                        {
                            return;
                        }
                        
                        // En mapas procedurales, buscar waypoint desde el ComponentGroup
                        CMP::waypoint* closest_waypoint = find_closest_waypoint_from_group(entityManager, waypointsGroup, physics->position);
                        
                        if (closest_waypoint)
                        {
                            // Calcular dirección hacia el waypoint
                            Vector3D direction = {
                                closest_waypoint->position.x_ - physics->position.x_,
                                closest_waypoint->position.y_ - physics->position.y_,
                                closest_waypoint->position.z_ - physics->position.z_
                            };
                            
                            // Normalizar la dirección
                            float length = std::sqrt(direction.x_ * direction.x_ + 
                                                    direction.y_ * direction.y_ + 
                                                    direction.z_ * direction.z_);
                            
                            if (length > 0.0f)
                            {
                                direction.x_ /= length;
                                direction.y_ /= length;
                                direction.z_ /= length;
                                
                                // Aplicar fuerza en dirección al waypoint
                                float strength = 40.0f;
                                physics->force.x_ += direction.x_ * strength;
                                physics->force.y_ += direction.y_ * strength;
                                physics->force.z_ += direction.z_ * strength;
                            }
                        }
                        
                        // Buscar jugador más cercano
                        Entity* target = find_closest_target(entityManager, &en);
                        
                        if (target)
                        {
                            // Perseguir al objetivo
                            pursue_target(entityManager, &en, target, delta_time);
                        }
                        else if (!closest_waypoint)
                        {
                            // Movimiento básico hacia adelante si no hay waypoint ni objetivo
                            move_forward(physics, delta_time);
                        }
                        
                        // Actualizar posición de render si existe
                        if (en.HasComponent<CMP::render>())
                        {
                            CMP::render *render = entityManager.render_comp.Get(&en);
                            render->position = physics->position;
                            
                            // Rotar el proyectil para que mire hacia su dirección
                            if (physics->speed.x_ != 0.0f || physics->speed.z_ != 0.0f)
                            {
                                render->rotation = std::atan2(physics->speed.x_, physics->speed.z_) * 180.0f / 3.14159f;
                            }
                        }
                        
                        // Verificar colisiones
                        if (check_collisions(entityManager, &en, collisionEngine))
                        {
                            // Marcar para destrucción si hubo colisión
                            projectiles_to_destroy.push_back(&en);
                        }
                        
                        // Marcar para destrucción si está muy lejos (distancia máxima de 500 unidades)
                        float max_distance_squared = 250000.0f; // 500^2
                        float current_distance_squared = physics->position.x_ * physics->position.x_ + 
                                                         physics->position.y_ * physics->position.y_ + 
                                                         physics->position.z_ * physics->position.z_;
                        
                        if (current_distance_squared > max_distance_squared)
                        {
                            projectiles_to_destroy.push_back(&en);
                        }
                    }
                });
            
            // Destruir proyectiles marcados
            for (Entity* projectile : projectiles_to_destroy)
            {
                destroy_projectile(entityManager, projectile);
            }
        }
        
    private:
        // Encontrar el objetivo más cercano (enemigo, excluyendo al lanzador) - MEJORADO PARA CARRERAS
        Entity* find_closest_target(EntityManager &entityManager, Entity* projectile)
        {
            if (!projectile->HasComponent<CMP::physic>())
            {
                return nullptr;
            }
            
            // Obtener el jugador que lanzó el proyectil
            Entity* shooter = find_projectile_shooter(entityManager, projectile);
            
            const auto &projectile_pos = entityManager.physics_comp.Get(projectile)->position;
            Entity* best_target = nullptr;
            float best_score = std::numeric_limits<float>::max();
            
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    // Saltar el propio proyectil
                    if (en.id == projectile->id)
                    {
                        return;
                    }
                     
                   // Saltar al jugador que lanzó el proyectil
                    if (shooter && en.id == shooter->id)
                    {
                        return;
                    }
                

                    if (en.HasComponent<CMP::physic>() && 
                        en.HasComponent<CMP::colision>() &&
                        !en.HasComponent<CMP::Item>())
                    {
                        // Verificar si es un jugador (tiene input o inventory)
                        bool is_player = en.HasComponent<CMP::input>() || en.HasComponent<CMP::Inventory>();
                        
                        // También considerar enemigos que no sean jugadores pero tengan física y colisión
                        if (is_player || en.HasComponent<CMP::percepcion_sensorial>())
                        {
                            const auto &target_pos = entityManager.physics_comp.Get(&en)->position;
                            CMP::physic *target_physics = entityManager.physics_comp.Get(&en);
                            
                            // Calcular distancia directa
                            float dx = projectile_pos.x_ - target_pos.x_;
                            float dy = projectile_pos.y_ - target_pos.y_;
                            float dz = projectile_pos.z_ - target_pos.z_;
                            float direct_distance = std::sqrt(dx * dx + dy * dy + dz * dz);
                            
                            // Solo considerar objetivos dentro del rango (aumentado a 200)
                            if (direct_distance <= 200.0f)
                            {
                                // Calcular puntuación basada en distancia y velocidad relativa
                                float distance_score = direct_distance;
                                
                                // Penalizar objetivos que se alejan rápidamente
                                if (target_physics)
                                {
                                    // Calcular velocidad relativa (qué tan rápido se aleja el objetivo)
                                    float target_speed = std::sqrt(
                                        target_physics->speed.x_ * target_physics->speed.x_ +
                                        target_physics->speed.y_ * target_physics->speed.y_ +
                                        target_physics->speed.z_ * target_physics->speed.z_
                                    );
                                    
                                    // Si el objetivo se mueve en dirección opuesta, penalizar más
                                    float dot_product = (dx * target_physics->speed.x_ + 
                                                        dy * target_physics->speed.y_ + 
                                                        dz * target_physics->speed.z_) / direct_distance;
                                    
                                    // Añadir penalización por velocidad de alejamiento
                                    float speed_penalty = std::max(0.0f, dot_product) * target_speed * 0.5f;
                                    distance_score += speed_penalty;
                                }
                                
                                // Preferir objetivos más cercanos
                                if (distance_score < best_score)
                                {
                                    best_score = distance_score;
                                    best_target = &en;
                                }
                            }
                        }
                    }
                });
            
            return best_target;
        }
        
        // Encontrar al jugador que lanzó el proyectil usando el shooter_id almacenado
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
            
            // Buscar la entidad con el ID del lanzador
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
        
        // Perseguir a un objetivo
        void pursue_target(EntityManager &entityManager, Entity* projectile, Entity* target, float delta_time)
        {
            if (!projectile->HasComponent<CMP::physic>() || !target->HasComponent<CMP::physic>())
            {
                return;
            }
            
            CMP::physic *projectile_physics = entityManager.physics_comp.Get(projectile);
            const auto &target_pos = entityManager.physics_comp.Get(target)->position;
            
            // Calcular dirección hacia el objetivo
            Vector3D direction = {
                target_pos.x_ - projectile_physics->position.x_,
                target_pos.y_ - projectile_physics->position.y_,
                target_pos.z_ - projectile_physics->position.z_
            };
            
            // Normalizar la dirección
            float length = std::sqrt(direction.x_ * direction.x_ + 
                                    direction.y_ * direction.y_ + 
                                    direction.z_ * direction.z_);
            
            if (length > 0.0f)
            {
                direction.x_ /= length;
                direction.y_ /= length;
                direction.z_ /= length;
                
                // Aplicar fuerza en dirección al objetivo
                float pursuit_strength = 80.0f;
                projectile_physics->force.x_ += direction.x_ * pursuit_strength;
                projectile_physics->force.y_ += direction.y_ * pursuit_strength;
                projectile_physics->force.z_ += direction.z_ * pursuit_strength;
                
                // Añadir un pequeño impulso hacia arriba para evitar el suelo
                projectile_physics->force.y_ += 5.0f;
            }
        }
        
        // Movimiento básico hacia adelante
        void move_forward(CMP::physic* physics, float delta_time)
        {
            if (!physics) return;
            
            float current_speed = std::sqrt(
                physics->speed.x_ * physics->speed.x_ +
                physics->speed.y_ * physics->speed.y_ +
                physics->speed.z_ * physics->speed.z_
            );
            
            if (current_speed < 5.0f)
            {
                physics->force.z_ += 30.0f;
            }
        }
        
        // Verificar colisiones con jugadores - MODIFICADA para excluir al lanzador
        bool check_collisions(EntityManager &entityManager, Entity* projectile, const PHX::CollisionEngine &collisionEngine)
        {
            if (!projectile->HasComponentPair<CMP::physic, CMP::colision>())
            {
                return false;
            }

            CMP::Item *item = entityManager.item_comp.Get(projectile);
            CMP::physic *projectile_phys = entityManager.physics_comp.Get(projectile);
            CMP::colision *projectile_collision = entityManager.collision_comp.Get(projectile);

            // Obtener el jugador que lanzó el proyectil
            Entity* shooter = find_projectile_shooter(entityManager, projectile);

            bool collision_detected = false;

            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    // Saltar el propio proyectil
                    if (en.id == projectile->id)
                    {
                        return;
                    }

                    // Saltar al jugador que lanzó el proyectil (EXCLUSIÓN DEL LANZADOR)
                    // EXCEPCIÓN: Si el item es el jabón (ID 4), el jugador SÍ se choca con él.
                    if (shooter && en.id == shooter->id && item->id != 4)
                    {
                        return;
                    }

                    // Verificar colisión con jugadores/enemigos usando CollisionEngine
                    if (en.HasComponentPair<CMP::physic, CMP::colision>() &&
                        !en.HasComponent<CMP::Item>())
                    {
                        CMP::physic *target_phys = entityManager.physics_comp.Get(&en);
                        CMP::colision *target_collision = entityManager.collision_comp.Get(&en);

                        // Usar CollisionEngine para testear colisión OBB
                        PHX::CollisionBodyView projectileView{.body = projectile_phys, .collider = projectile_collision};
                        PHX::CollisionBodyView targetView{.body = target_phys, .collider = target_collision};
                        
                        if (collisionEngine.TestCollision(projectileView, targetView))
                        {
                            collision_detected = true;
                            
                            // Registrar impacto para sincronización de red
                            ProjectileImpact impact;
                            impact.projectile = projectile;
                            impact.target = &en;
                            impact.hitPosition = projectile_phys->position;
                            recentImpacts.push_back(impact);
                            
                            if (projectile_collision)
                            {
                                projectile_collision->canCollide = false;
                            }
                            if (item)
                            {
                                SYS::ItemEffectSystem::apply_attack_effect(entityManager, &en, *item);
                            }
                        }
                    }
                });

            return collision_detected;
        }
    }; // Fin de la struct ProjectileSystem

    // Definición de la variable estática
    inline std::vector<ProjectileSystem::ProjectileImpact> ProjectileSystem::recentImpacts;
} // Fin del namespace SYS
