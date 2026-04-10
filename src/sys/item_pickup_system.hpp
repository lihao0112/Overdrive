#pragma once

#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../Types/Vector3D.hpp"
#include "../cmp/inventory.hpp"
#include "../cmp/item.hpp"
#include "inventory_management_system.hpp"
#include <cmath>

namespace SYS
{
    struct ItemPickupSystem
    {

        void handle_item_collection(EntityManager &entityManager)
        {
            entityManager.entities.ForEach(
                [&](Entity &player)
                {
                    if (player.HasComponent<CMP::Inventory>() && player.HasComponent<CMP::physic>() &&
                        player.HasComponent<CMP::colision>())
                    {
                        CMP::Inventory *player_inventory = entityManager.inventory_comp.Get(&player);
                        CMP::physic *player_physics = entityManager.physics_comp.Get(&player);
                        CMP::colision *player_collision = entityManager.collision_comp.Get(&player);
                        entityManager.entities.ForEach(
                            [&](Entity &item_entity)
                            {
                                if (item_entity.HasComponent<CMP::ItemPickupComponent>() && item_entity.HasComponent<CMP::physic>() &&
                                    item_entity.HasComponent<CMP::colision>())
                                {
                                    CMP::ItemPickupComponent *item_pickUp = entityManager.item_pickUp_comp.Get(&item_entity);
                                    CMP::physic *item_physics = entityManager.physics_comp.Get(&item_entity);
                                    CMP::colision *item_collision = entityManager.collision_comp.Get(&item_entity);
                                    if (!item_pickUp->can_be_picked_up)
                                    {
                                        return;
                                    }
                                    float dx = player_physics->position.x_ - item_physics->position.x_;
                                    float dy = player_physics->position.y_ - item_physics->position.y_;
                                    float dz = player_physics->position.z_ - item_physics->position.z_;
                                    float distance = std::sqrt(dx * dx + dy * dy + dz * dz);

                                    float player_radius =
                                        std::sqrt(player_collision->collisionRadiusX * player_collision->collisionRadiusX +
                                                  player_collision->collisionRadiusZ * player_collision->collisionRadiusZ);
                                    float collection_distance = player_radius + item_pickUp->pickup_radius;
                                    if (distance <= collection_distance)
                                    {
                                        auto item = DATA::ItemLibrary::get_item_by_id(item_pickUp->item_id);

                                        if (InventoryManagementSystem::add_item_to_inventory(*player_inventory, item))
                                        {
                                            std::cout << "Item recolectado: " << item.name << std::endl;

                                            // Solo destruir el item si NO es permanente
                                            if (!item_pickUp->is_permanent)
                                            {
                                                entityManager.item_pickUp_comp.Remove(&item_entity);
                                                entityManager.render_comp.Remove(&item_entity);
                                                entityManager.physics_comp.Remove(&item_entity);
                                            }
                                            else
                                            {
                                                std::cout << "Item permanente - no se destruye" << std::endl;
                                            }
                                        }
                                    }
                                }
                                else if (item_entity.HasComponent<CMP::Item>() && item_entity.HasComponent<CMP::physic>() &&
                                         item_entity.HasComponent<CMP::colision>())
                                {
                                    // Excluir proyectiles (items de tipo ATTACK)
                                    CMP::Item *item = entityManager.item_comp.Get(&item_entity);
                                    if (item && item->type == CMP::ItemType::ATTACK)
                                    {
                                        // Este es un proyectil, no un ítem recolectable
                                        return;
                                    }
                                    
                                    CMP::physic *item_physics = entityManager.physics_comp.Get(&item_entity);
                                    CMP::colision *item_collision = entityManager.collision_comp.Get(&item_entity);

                                    float dx = player_physics->position.x_ - item_physics->position.x_;
                                    float dy = player_physics->position.y_ - item_physics->position.y_;
                                    float dz = player_physics->position.z_ - item_physics->position.z_;
                                    float distance = std::sqrt(dx * dx + dy * dy + dz * dz);

                                    float player_radius =
                                        std::sqrt(player_collision->collisionRadiusX * player_collision->collisionRadiusX +
                                                  player_collision->collisionRadiusZ * player_collision->collisionRadiusZ);
                                    float item_radius = std::sqrt(item_collision->collisionRadiusX * item_collision->collisionRadiusX +
                                                                  item_collision->collisionRadiusZ * item_collision->collisionRadiusZ);
                                    float collection_distance = player_radius + item_radius;
                                    if (distance <= collection_distance)
                                    {
                                        if (InventoryManagementSystem::add_item_to_inventory(*player_inventory, *item))
                                        {
                                            std::cout << "Item recolectado (compatibilidad): " << item->name << std::endl;

                                            entityManager.item_comp.Remove(&item_entity);
                                            entityManager.render_comp.Remove(&item_entity);
                                            entityManager.physics_comp.Remove(&item_entity);
                                        }
                                    }
                                }
                            });
                    }
                });
        }

        void create_world_item(EntityManager &entityManager, uint32_t item_id, const Vector3D &position, float pickup_radius = 1.0f)
        {
            auto *entity = entityManager.AddEntity();

            CMP::ItemPickupComponent item_pickup_cmp =
                CMP::ItemPickupComponent{.item_id = item_id, .can_be_picked_up = true, .pickup_radius = pickup_radius};

            CMP::physic physic_cmp = CMP::physic{.position = position,
                                                 .axis_of_rotation = {0.0f, 1.0f, 0.0f},
                                                 .speed = {0.0f, 0.0f, 0.0f},
                                                 .acceleration = {0.0f, 0.0f, 0.0f},
                                                 .force = {0.0f, 0.0f, 0.0f},
                                                 .rotation = 0.0f,
                                                 .friction = 0.0f,
                                                 .mass = 0.1f,
                                                 .maxSpeed = 0.0f};

            CMP::colision collision_cmp =
                CMP::colision{.collisionRadiusX = pickup_radius, .collisionRadiusZ = pickup_radius, .canCollide = true};
            entityManager.item_pickUp_comp.Add(entity, item_pickup_cmp);
            entityManager.physics_comp.Add(entity, physic_cmp);
            entityManager.collision_comp.Add(entity, collision_cmp);
        }

        void update(EntityManager &entityManager) { handle_item_collection(entityManager); }
    };
} // namespace SYS
