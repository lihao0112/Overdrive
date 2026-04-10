#pragma once

#include "../ECS/EntityManager.hpp"
#include "../cmp/inventory.hpp"
#include "../cmp/item.hpp"
#include "../ECS/Entity.hpp"
#include "inventory_management_system.hpp"
#include "projectile_system.hpp"
#include "bouncing_projectile_system.hpp"
#include "../Types/Vector3D.hpp"

namespace SYS
{
    struct ItemUsageSystem
    {

        static Entity* use_item_with_projectile(EntityManager &entityManager, Entity *user, CMP::Item &item)
        {
            // Verificar si el item está en cooldown
            if (item.is_on_cooldown())
            {
                return nullptr;
            }

            if (item.quantity <= 0)
                    return nullptr;

            // =========================
            // BOOSTER (PRIMERO)
            // =========================
            if (item.id == 6)
            {
                auto* phys = entityManager.physics_comp.Get(user);
                if (!phys) return nullptr;

                if (phys->speed_booster_stacks >= 10)
                    return nullptr;

                phys->speed_booster_stacks++;

                phys->maxSpeed = phys->base_max_speed * pow(1.01f, phys->speed_booster_stacks);

                phys->nitroAmount = std::min(1.0f, phys->nitroAmount + 0.1f);

                std::cout << "[ITEM] Booster aplicado. Stacks: "
                        << phys->speed_booster_stacks << std::endl;

                item.quantity--;
                return nullptr;
            }

            if (item.quantity > 0)
            {
                item.quantity--;
                
                // Iniciar cooldown
                item.start_cooldown();
               
                if (item.type == CMP::ItemType::ATTACK || item.type == CMP::ItemType::ENEMY_DEBUFF)
                {
                    return create_attack_projectile(entityManager, user, item);
                }
                else
                {
                    item.is_active = true;
                    item.active_time = 0.0f;
                    return nullptr;
                }
            }
            return nullptr;
        }

        static bool use_item(EntityManager &entityManager, Entity *user, CMP::Item &item)
        {
            Entity* projectile = use_item_with_projectile(entityManager, user, item);
            return (projectile != nullptr) || (item.type != CMP::ItemType::ATTACK && item.type != CMP::ItemType::ENEMY_DEBUFF);
        }
        
        static bool use_item(CMP::Item &item)
        {
            // Verificar si el item está en cooldown
            if (item.is_on_cooldown())
            {
                return false;
            }
           
            if (item.quantity > 0)
            {
                item.quantity--;
                // Iniciar cooldown
                item.start_cooldown();
                item.is_active = true;
                item.active_time = 0.0f;
                return true;
            }
            return false;
        }

        static bool use_selected_item(CMP::Inventory &inventory)
        {
            if (inventory.selected_slot >= 0 && static_cast<size_t>(inventory.selected_slot) < inventory.items.size())
            {
                return use_item(inventory.items[inventory.selected_slot]);
            }
            return false;
        }

        void process_usage_requests(EntityManager &entityManager)
        {
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (en.HasComponent<CMP::ItemUsageComponent>())
                    {
                        CMP::ItemUsageComponent *usage = entityManager.item_usage_comp.Get(&en);
                        if (en.HasComponent<CMP::Inventory>())
                        {
                            CMP::Inventory *inventory = entityManager.inventory_comp.Get(&en);
                            if (usage->inventory_slot >= 0)
                            {
                                if (usage->inventory_slot < static_cast<int32_t>(inventory->items.size()))
                                {
                                    use_item(inventory->items[usage->inventory_slot]);
                                }
                            }
                            else if (usage->item_id > 0)
                            {
                                auto *item = InventoryManagementSystem::get_item_by_id(*inventory, usage->item_id);
                                if (item)
                                {
                                    use_item(*item);
                                }
                            }
                        }
                        usage->use_requested = false;
                    }
                });
        }

        void update_active_items(EntityManager &entityManager, float delta_time)
        {
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (en.HasComponent<CMP::Inventory>())
                    {
                        CMP::Inventory *inventory = entityManager.inventory_comp.Get(&en);
                        for (auto &item : inventory->items)
                        {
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
                    }
                    if (en.HasComponent<CMP::ItemUsageComponent>())
                    {
                        CMP::Item *item = entityManager.item_comp.Get(&en);
                        if (item->is_active && item->duration > 0.0f)
                        {
                            item->active_time += delta_time;
                            if (item->active_time >= item->duration)
                            {
                                item->is_active = false;
                                item->active_time = 0.0f;
                            }
                        }
                    }
                });
        }

        void update(EntityManager &entityManager, float delta_time)
        {
            process_usage_requests(entityManager);
            update_active_items(entityManager, delta_time);
        }
        
    private:
        static Entity* create_attack_projectile(EntityManager &entityManager, Entity *user, const CMP::Item &item)
        {
            if (!user || !user->HasComponent<CMP::physic>())
            {
                return nullptr;
            }
            
            // Obtener posición y dirección del usuario
            CMP::physic *user_physics = entityManager.physics_comp.Get(user);
            Vector3D start_position = user_physics->position;
            
            // Usar la dirección actual del usuario, o hacia adelante por defecto
            Vector3D initial_direction = {0.0f, 0.0f, 1.0f};

            if (item.id == 4) // Lógica específica para el JABÓN
            {
                // Calcular dirección opuesta para soltarlo atrás
                Vector3D back_dir = (user_physics->dir.x_ == 0 && user_physics->dir.z_ == 0) 
                                    ? Vector3D{0,0,-1} 
                                    : user_physics->dir * -1.0f;
                
                // Posicionar en el suelo un poco detrás del coche
                start_position.x_ += back_dir.x_ * 5.0f;
                start_position.y_ = 0.2f; // Casi pegado al suelo
                start_position.z_ += back_dir.z_ * 5.0f;
                
                // Al pasar dirección {0,0,0}, el ProjectileSystem debería dejarlo quieto
                return ProjectileSystem::create_projectile(entityManager, item, start_position, {0,0,0}, user, nullptr);
            }

            else if (item.id == 7) // PINCHOS
            {
                Vector3D back_dir = (user_physics->dir.x_ == 0 && user_physics->dir.z_ == 0) 
                                    ? Vector3D{0,0,-1} 
                                    : user_physics->dir * -1.0f;

                // Posicionar detrás del coche
                start_position.x_ += back_dir.x_ * 5.0f;
                start_position.y_ = 0.1f; // pegado al suelo
                start_position.z_ += back_dir.z_ * 5.0f;

                // Crear proyectil SIN movimiento
                Entity* spike = ProjectileSystem::create_projectile(
                    entityManager,
                    item,
                    start_position,
                    {0,0,0}, // IMPORTANTE: sin velocidad
                    user,
                    nullptr
                );

                // 🔥 CLAVE: configurar su vida en el mundo
                if (spike && spike->HasComponent<CMP::Item>())
                {
                    CMP::Item* spike_item = entityManager.item_comp.Get(spike);
                    spike_item->active_time = 0.0f;
                    spike_item->duration = 30.0f; // ⏱️ VIDA EN EL MUNDO
                }

                return spike;
            }

            else if (item.id == 8) // TNT
            {
                Vector3D back_dir = (user_physics->dir.x_ == 0 && user_physics->dir.z_ == 0) 
                                    ? Vector3D{0,0,-1} 
                                    : user_physics->dir * -1.0f;

                // Posicionar detrás del coche
                start_position.x_ += back_dir.x_ * 5.0f;
                start_position.y_ = 0.1f; // pegado al suelo
                start_position.z_ += back_dir.z_ * 5.0f;

                // Crear TNT SIN movimiento
                Entity* tnt = ProjectileSystem::create_projectile(
                    entityManager,
                    item,
                    start_position,
                    {0,0,0},
                    user,
                    nullptr
                );

                // Vida en el mundo
                if (tnt && tnt->HasComponent<CMP::Item>())
                {
                    CMP::Item* tnt_item = entityManager.item_comp.Get(tnt);
                    tnt_item->active_time = 0.0f;
                    tnt_item->duration = 30.0f;
                }

                return tnt;
            }
            
            // Crear el proyectil según el tipo de item
            if (item.type == CMP::ItemType::ENEMY_DEBUFF) // Orbe Rebote Debuff (ID 3)
            {
                return BouncingProjectileSystem::create_bouncing_projectile(entityManager, item, start_position, initial_direction, user, nullptr);
            }
            else
            {
                return ProjectileSystem::create_projectile(entityManager, item, start_position, initial_direction, user, nullptr);
            }
        }
    };
} // namespace SYS
