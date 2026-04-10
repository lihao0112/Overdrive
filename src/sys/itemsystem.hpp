#pragma once

#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../Types/Vector3D.hpp"
#include "../physics/engine/CollisionEngine.hpp"
#include "inventory_management_system.hpp"
#include "item_effect_system.hpp"
#include "item_pickup_system.hpp"
#include "item_usage_system.hpp"
#include "projectile_system.hpp"
#include "bouncing_projectile_system.hpp"

namespace SYS
{
    struct ItemSystem
    {
        InventoryManagementSystem inventorySystem;
        ItemUsageSystem usageSystem;
        ItemEffectSystem effectSystem;
        ItemPickupSystem pickupSystem;
        ProjectileSystem projectileSystem;
        BouncingProjectileSystem bouncingProjectileSystem;

        ItemSystem() = default;

        static bool use_item(CMP::Item &item) { return ItemUsageSystem::use_item(item); }

        static void update_item(CMP::Item &item, float delta_time)
        {
            // Actualizar cooldown
            item.update_cooldown(delta_time);
            
            if (item.is_active && item.duration > 0.0f)
            {
                item.active_time += delta_time;
                if (item.active_time >= item.duration)
                {
                    item.is_active = false;
                    item.active_time = 0.0f;
                }
            }
        }

        static bool is_item_available(const CMP::Item &item) { return item.quantity > 0; }

        static void add_item_quantity(CMP::Item &item, uint32_t amount) { item.quantity += amount; }

        static bool add_item_to_inventory(CMP::Inventory &inventory, const CMP::Item &new_item)
        {
            return InventoryManagementSystem::add_item_to_inventory(inventory, new_item);
        }

        static bool remove_item_from_inventory(CMP::Inventory &inventory, uint32_t item_id, uint32_t quantity = 1)
        {
            return InventoryManagementSystem::remove_item_from_inventory(inventory, item_id, quantity);
        }

        static bool use_selected_item(CMP::Inventory &inventory) { return ItemUsageSystem::use_selected_item(inventory); }

        static bool select_slot(CMP::Inventory &inventory, int32_t slot)
        {
            return InventoryManagementSystem::select_slot(inventory, slot);
        }

        static CMP::Item *get_selected_item(CMP::Inventory &inventory)
        {
            return InventoryManagementSystem::get_selected_item(inventory);
        }

        static CMP::Item *get_item_by_id(CMP::Inventory &inventory, uint32_t item_id)
        {
            return InventoryManagementSystem::get_item_by_id(inventory, item_id);
        }

        static bool is_inventory_full(const CMP::Inventory &inventory)
        {
            return InventoryManagementSystem::is_inventory_full(inventory);
        }

        static bool is_inventory_empty(const CMP::Inventory &inventory)
        {
            return InventoryManagementSystem::is_inventory_empty(inventory);
        }

        static size_t get_occupied_slots(const CMP::Inventory &inventory)
        {
            return InventoryManagementSystem::get_occupied_slots(inventory);
        }

        static size_t get_free_slots(const CMP::Inventory &inventory) { return InventoryManagementSystem::get_free_slots(inventory); }

        static void update_inventory_items(CMP::Inventory &inventory, float delta_time)
        {
            for (auto &item : inventory.items)
            {
                update_item(item, delta_time);
            }
        }

        static void cleanup_inventory(CMP::Inventory &inventory) { InventoryManagementSystem::cleanup_inventory(inventory); }

        void update(EntityManager &entityManager, float deltaTime, const PHX::CollisionEngine &collisionEngine)
        {
            inventorySystem.update(entityManager);
            usageSystem.update(entityManager, deltaTime);
            effectSystem.update(entityManager, deltaTime);
            pickupSystem.update(entityManager);
            projectileSystem.update(entityManager, deltaTime, collisionEngine);
            bouncingProjectileSystem.update(entityManager, deltaTime, collisionEngine);
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (en.HasComponentPair<CMP::Item, CMP::render>())
                    {
                        CMP::render *render = entityManager.render_comp.Get(&en);
                        render->rotation += deltaTime * 50.0f;
                    }
                });
        }

        void create_world_item(EntityManager &entityManager, const CMP::Item &item_template, const Vector3D &position,
                               NM::Modelo *model = nullptr)
        {
            auto *entity = entityManager.AddEntity();
            entityManager.item_comp.Add(entity, item_template);

            if (model)
            {
                CMP::render render_cmp = CMP::render{.model = model,
                                                     .scale = {0.5f, 0.5f, 0.5f},
                                                     .color =  0xFFFF00FF ,
                                                     .position = position,
                                                     .axis_of_rotation = {0.0f, 1.0f, 0.0f},
                                                     .rotation = 0.0f};
                entityManager.render_comp.Add(entity, render_cmp);
            }

            CMP::physic physic_cmp = CMP::physic{.position = position,
                                                 .axis_of_rotation = {0.0f, 1.0f, 0.0f},
                                                 .speed = {0.0f, 0.0f, 0.0f},
                                                 .acceleration = {0.0f, 0.0f, 0.0f},
                                                 .force = {0.0f, 0.0f, 0.0f},
                                                 .rotation = 0.0f,
                                                 .friction = 0.0f,
                                                 .mass = 0.1f,
                                                 .maxSpeed = 0.0f};

            CMP::colision collision_cmp = CMP::colision{.collisionRadiusX = 0.5f, .collisionRadiusZ = 0.5f, .canCollide = true};

            CMP::ItemPickupComponent item_pickup_cmp =
                CMP::ItemPickupComponent{.item_id = item_template.id, .can_be_picked_up = true, .pickup_radius = 0.5f};
            entityManager.physics_comp.Add(entity, physic_cmp);
            entityManager.collision_comp.Add(entity, collision_cmp);
            entityManager.item_pickUp_comp.Add(entity, item_pickup_cmp);
        }

        void create_world_item_new(EntityManager &entityManager, uint32_t item_id, const Vector3D &position,
                                   float pickup_radius = 1.0f)
        {
            pickupSystem.create_world_item(entityManager, item_id, position, pickup_radius);
        }
    };
} // namespace SYS
