#pragma once

#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../Types/Vector3D.hpp"
#include "../cmp/inventory.hpp"
#include "../cmp/item.hpp"

namespace SYS
{
    struct ItemEffectSystem
    {

        void apply_item_effects(EntityManager &entityManager)
        {
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (en.HasComponentPair<CMP::Inventory, CMP::physic>())
                    {
                        CMP::Inventory *inventory = entityManager.inventory_comp.Get(&en);
                        CMP::physic *physics = entityManager.physics_comp.Get(&en);
                        bool has_ongoing_effect = false;
                        if (en.HasComponent<CMP::ItemEffectComponent>())
                        {
                            CMP::ItemEffectComponent *effect = entityManager.item_effect_comp.Get(&en);
                            if (effect->remaining_duration > 0.0f)
                            {
                                has_ongoing_effect = true;

                                if (effect->effect_type == CMP::ItemType::ATTACK)
                                {

                                    // INMOVILIZACIÓN
                                    if (effect->is_immobilized)
                                    {
                                        physics->maxSpeed = 0.1f;
                                    }
                                }

                                // Aplicar el efecto existente
                                if (effect->effect_type == CMP::ItemType::SELF_BUFF)
                                {
                                    if (effect->base_max_speed <= 0.0f)
                                    {
                                        effect->base_max_speed = physics->maxSpeed;
                                    }
                                    float boosted_base = effect->base_max_speed;

                                    // aplicar boosters permanentes
                                    if (physics->speed_booster_stacks > 0)
                                    {
                                        boosted_base = physics->base_max_speed * pow(1.01f, physics->speed_booster_stacks);
                                    }

                                    physics->maxSpeed = boosted_base * effect->buff_effect.speed_multiplier;
                                }
                            }
                        }

                        // Luego, procesar ítems activos del inventario
                        bool has_active_buff = false;
                        float speed_multiplier = 1.0f;
                        float damage_multiplier = 1.0f;
                        float defense_multiplier = 1.0f;

                        for (const auto &item : inventory->items)
                        {
                            if (item.is_active)
                            {
                                if (item.type == CMP::ItemType::SELF_BUFF)
                                {
                                    has_active_buff = true;
                                    speed_multiplier *= item.buff_data.speed_multiplier;
                                    damage_multiplier *= item.buff_data.damage_multiplier;
                                    defense_multiplier *= item.buff_data.defense_multiplier;

                                    if (!en.HasComponent<CMP::ItemEffectComponent>())
                                    {
                                        CMP::ItemEffectComponent effect = CMP::ItemEffectComponent{};
                                        effect.base_max_speed = physics->maxSpeed;
                                        entityManager.item_effect_comp.Add(&en, effect);
                                    }
                                    CMP::ItemEffectComponent *effect = entityManager.item_effect_comp.Get(&en);
                                    effect->source_item_id = item.id;
                                    effect->effect_type = CMP::ItemType::SELF_BUFF;
                                    // Usar la duración restante del ítem
                                    effect->remaining_duration = item.duration - item.active_time;
                                    effect->buff_effect.speed_multiplier = speed_multiplier;
                                    effect->buff_effect.damage_multiplier = damage_multiplier;
                                    effect->buff_effect.defense_multiplier = defense_multiplier;
                                }
                                else if (item.type == CMP::ItemType::ENEMY_DEBUFF)
                                {
                                    apply_debuff_to_others(entityManager, &en, item);
                                }
                            }
                        }

                        // Si hay un buff activo en el inventario, aplicar sus efectos
                        if (has_active_buff && !has_ongoing_effect)
                        {
                            if (!en.HasComponent<CMP::ItemEffectComponent>())
                            {
                                CMP::ItemEffectComponent effect = CMP::ItemEffectComponent{};
                                effect.base_max_speed = physics->maxSpeed;
                                entityManager.item_effect_comp.Add(&en, effect);
                            }

                            CMP::ItemEffectComponent *effect = entityManager.item_effect_comp.Get(&en);

                            if (effect->base_max_speed <= 0.0f)
                            {
                                effect->base_max_speed = physics->maxSpeed;
                            }

                            physics->maxSpeed = effect->base_max_speed * speed_multiplier;
                        }
                    }
                });
        }

        void update_existing_effects(EntityManager &entityManager, float delta_time)
        {
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (en.HasComponent<CMP::ItemEffectComponent>())
                    {
                        CMP::ItemEffectComponent *effect = entityManager.item_effect_comp.Get(&en);
                        effect->remaining_duration -= delta_time;

                        if (effect->remaining_duration <= 0.0f)
                        {
                            if (en.HasComponent<CMP::physic>())
                            {
                                CMP::physic *physic = entityManager.physics_comp.Get(&en);
                                if (effect->effect_type == CMP::ItemType::SELF_BUFF)
                                {
                                    physic->maxSpeed = effect->base_max_speed;
                                }
                                else if (effect->effect_type == CMP::ItemType::ENEMY_DEBUFF)
                                {
                                    physic->maxSpeed /= (1.0f - effect->debuff_effect.speed_reduction);

                                    physic->turnSpeed = effect->base_turn_speed;
                                    physic->turnInertia = effect->base_turn_inertia;
                                }
                                else if (effect->effect_type == CMP::ItemType::ATTACK)
                                {
                                    if (en.HasComponent<CMP::physic>())
                                    {
                                        CMP::physic *physic = entityManager.physics_comp.Get(&en);

                                        // Restaurar velocidad original
                                        if (effect->is_immobilized)
                                        {
                                            physic->maxSpeed = effect->base_max_speed;
                                            physic->speed = {0.0f, 0.0f, 0.0f};
                                            effect->is_immobilized = false;
                                        }

                                        if (effect->engine_disabled)
                                        {
                                            effect->engine_disabled = false;
                                        }

                                        // Restaurar jabón
                                        if (effect->source_item_id == 4)
                                        {
                                            physic->lateralFriction = 0.4f;
                                            physic->steerStrength = 0.8f;

                                            // Volver exactamente a la rotación original
                                            physic->rotation = effect->initial_rotation;

                                            physic->drifting = false;
                                            physic->currentTurn = 0.0f;
                                        }
                                    }
                                }
                            }
                            
                            entityManager.item_effect_comp.Remove(&en);
                        }

                        else if (effect->effect_type == CMP::ItemType::ATTACK)
                        {
                            if (en.HasComponent<CMP::physic>())
                            {
                                CMP::physic *physic = entityManager.physics_comp.Get(&en);

                                // 🧊 INMOVILIZACIÓN
                                if (effect->is_immobilized)
                                {
                                    physic->maxSpeed = 0.1f;
                                    physic->speed.x_ *= 0.9f;
                                    physic->speed.y_ *= 0.9f;
                                    physic->speed.z_ *= 0.9f;
                                }

                                if (effect->engine_disabled)
                                {
                                    // no hace falta tocar velocidad
                                    // solo mantener estado activo
                                }

                                // EFECTO JABÓN
                                if (effect->source_item_id == 4)
                                {
                                    float total_duration = 3.0f;
                                    float elapsed = total_duration - effect->remaining_duration;

                                    // Girar sobre sí mismo (sin desplazamiento)
                                    float spin_speed = 520.0f; // grados por segundo (2 vueltas por segundo)
                                    physic->rotation = effect->initial_rotation + spin_speed * elapsed;

                                    // Cancelar movimiento lateral (MUY IMPORTANTE)
                                    physic->speed.x_ = 0.0f;
                                    physic->speed.z_ = 0.0f;

                                    // Opcional: pequeño damping vertical
                                    physic->speed.y_ *= 0.9f;

                                    // Sin control
                                    physic->steerStrength = 0.0f;
                                }
                            }
                        }

                        else if (effect->effect_type == CMP::ItemType::ATTACK && effect->is_immobilized)
                        {
                           
                            if (en.HasComponent<CMP::physic>())
                            {
                                CMP::physic *physic = entityManager.physics_comp.Get(&en);
                                physic->maxSpeed = 0.1f; 
                                physic->speed.x_ *= 0.9f;
                                physic->speed.y_ *= 0.9f;
                                physic->speed.z_ *= 0.9f;
                            }
                        }
                    }
                });
        }

        void update(EntityManager &entityManager, float delta_time)
        {
            apply_item_effects(entityManager);
            update_existing_effects(entityManager, delta_time);
        }

        static void apply_attack_effect(EntityManager &entityManager, Entity *target_entity, const CMP::Item &item)
        {
            if (!target_entity || !target_entity->HasComponent<CMP::physic>())
            {
                return;
            }

            if (item.type != CMP::ItemType::ATTACK)
            {
                return;
            }

            CMP::physic *physics = entityManager.physics_comp.Get(target_entity);
            
            bool already_has_effect = false;
            if (target_entity->HasComponent<CMP::ItemEffectComponent>())
            {
                CMP::ItemEffectComponent *existing_effect = entityManager.item_effect_comp.Get(target_entity);
                if (existing_effect->source_item_id == item.id &&
                    existing_effect->effect_type == CMP::ItemType::ATTACK &&
                    existing_effect->remaining_duration > 0.0f)
                {
                    already_has_effect = true;
                }
            }

            if (!already_has_effect)
            {
                if (!target_entity->HasComponent<CMP::ItemEffectComponent>())
                {
                    CMP::ItemEffectComponent effect = CMP::ItemEffectComponent{};
                    effect.base_max_speed = physics->maxSpeed;
                    entityManager.item_effect_comp.Add(target_entity, effect);
                }
                
                CMP::ItemEffectComponent *effect = entityManager.item_effect_comp.Get(target_entity);
                effect->source_item_id = item.id;
                effect->effect_type = CMP::ItemType::ATTACK;

                // Resetear flags primero
                effect->is_immobilized = false;
                effect->engine_disabled = false;

                // DIFERENCIAR POR ITEM
                if (item.id == 5) // EMP (ejemplo)
                {
                    effect->engine_disabled = true;
                    effect->engine_disabled_duration = item.attack_data.disable_engine_duration;
                    effect->remaining_duration = item.attack_data.disable_engine_duration;
                }
                else if (item.id == 1) // por ejemplo hielo
                {
                    effect->is_immobilized = true;
                    effect->remaining_duration = item.attack_data.immobilize_duration;
                }
                else if (item.id == 4) // JABÓN
                {
                    effect->remaining_duration = 3.0f; // o lo que quieras
                    effect->initial_rotation = physics->rotation;   // guardar rotación inicial
                }

                else if (item.id == 7) // PINCHOS
                {
                    effect->effect_type = CMP::ItemType::ENEMY_DEBUFF;

                    effect->remaining_duration = 8.0f;

                    effect->debuff_effect.speed_reduction = 0.4f;

                    CMP::physic* phys = entityManager.physics_comp.Get(target_entity);

                    // Guardar valores base
                    effect->base_max_speed = phys->maxSpeed;
                    effect->base_turn_speed = phys->turnSpeed;
                    effect->base_turn_inertia = phys->turnInertia;

                    // Aplicar efecto
                    phys->maxSpeed *= (1.0f - 0.6f); // -40% velocidad
                    phys->turnSpeed *= 0.6f;         // peor giro
                    phys->turnInertia *= 1.5f;       // más torpe
                }

                else if (item.id == 8) // TNT
                {
                    effect->remaining_duration = item.attack_data.disable_engine_duration;

                    effect->engine_disabled = true;
                    effect->engine_disabled_duration = item.attack_data.disable_engine_duration;

                    CMP::physic* phys = entityManager.physics_comp.Get(target_entity);

                    // EMPUJÓN HACIA ATRÁS (explosión)
                    Vector3D knockback = {
                        -phys->speed.x_ * 2.5f,
                        8.0f, // hacia arriba
                        -phys->speed.z_ * 2.5f
                    };

                    phys->speed = knockback;
                }

                else
                {
                    // fallback por si acaso
                    effect->remaining_duration = std::max(
                        item.attack_data.disable_engine_duration,
                        item.attack_data.immobilize_duration
                    );
                }

                effect->base_max_speed = physics->maxSpeed;
            }
        }

        static void apply_debuff_effect(EntityManager &entityManager, Entity *target_entity, const CMP::Item &item)
        {
            if (!target_entity || !target_entity->HasComponent<CMP::physic>())
            {
                return;
            }

            if (item.type != CMP::ItemType::ENEMY_DEBUFF)
            {
                return;
            }

            bool already_has_effect = false;
            if (target_entity->HasComponent<CMP::ItemEffectComponent>())
            {
                CMP::ItemEffectComponent *existing_effect = entityManager.item_effect_comp.Get(target_entity);
                if (existing_effect->source_item_id == item.id &&
                    existing_effect->effect_type == CMP::ItemType::ENEMY_DEBUFF &&
                    existing_effect->remaining_duration > 0.0f)
                {
                    already_has_effect = true;
                }
            }

            if (!already_has_effect)
            {
                if (!target_entity->HasComponent<CMP::ItemEffectComponent>())
                {
                    CMP::ItemEffectComponent effect = CMP::ItemEffectComponent{};
                    entityManager.item_effect_comp.Add(target_entity, effect);
                }
                
                CMP::ItemEffectComponent *effect = entityManager.item_effect_comp.Get(target_entity);
                effect->source_item_id = item.id;
                effect->effect_type = CMP::ItemType::ENEMY_DEBUFF;
                effect->remaining_duration = item.debuff_data.duration;
                effect->debuff_effect.speed_reduction = item.debuff_data.speed_reduction;
                effect->debuff_effect.damage_reduction = item.debuff_data.damage_reduction;

                CMP::physic *physics = entityManager.physics_comp.Get(target_entity);
                physics->maxSpeed *= (1.0f - item.debuff_data.speed_reduction);
            }
        }

      private:
        void apply_debuff_to_others(EntityManager &entityManager, Entity *source_entity, const CMP::Item &item)
        {
            if (!source_entity->HasComponent<CMP::physic>())
            {
                return;
            }

            // Solo aplicar debuff si el item está activo
            if (!item.is_active)
            {
                return;
            }

            const auto &source_pos = entityManager.physics_comp.Get(source_entity)->position;
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (en.id == source_entity->id)
                    {
                        return;
                    }
                    if (en.HasComponent<CMP::physic>())
                    {
                        const auto &target_pos = entityManager.physics_comp.Get(&en)->position;
                        float dx = source_pos.x_ - target_pos.x_;
                        float dy = source_pos.y_ - target_pos.y_;
                        float dz = source_pos.z_ - target_pos.z_;
                        float distance = std::sqrt(dx * dx + dy * dy + dz * dz);

                        float effect_range = 0.0f;
                        if (item.type == CMP::ItemType::ATTACK)
                        {
                            effect_range = item.attack_data.range;
                        }
                        else if (item.type == CMP::ItemType::ENEMY_DEBUFF)
                        {
                            // Rango de efecto a emitir cuando el ítem está activo (puede ajustarse)
                            effect_range = 10.0f;
                        }

                        if (distance <= effect_range)
                        {
                            // Verificar si ya tiene un efecto del mismo item
                            bool already_has_effect = false;
                            if (en.HasComponent<CMP::ItemEffectComponent>())
                            {
                                CMP::ItemEffectComponent *existing_effect = entityManager.item_effect_comp.Get(&en);
                                if (existing_effect->source_item_id == item.id &&
                                    existing_effect->effect_type == CMP::ItemType::ENEMY_DEBUFF &&
                                    existing_effect->remaining_duration > 0.0f)
                                {
                                    already_has_effect = true;
                                }
                            }

                            if (!already_has_effect)
                            {
                                if (!en.HasComponent<CMP::ItemEffectComponent>())
                                {
                                    CMP::ItemEffectComponent effect = CMP::ItemEffectComponent{};
                                    entityManager.item_effect_comp.Add(&en, effect);
                                }
                                CMP::ItemEffectComponent *effect = entityManager.item_effect_comp.Get(&en);
                                effect->source_item_id = item.id;
                                effect->effect_type = CMP::ItemType::ENEMY_DEBUFF;
                                effect->remaining_duration = item.debuff_data.duration;
                                effect->debuff_effect.speed_reduction = item.debuff_data.speed_reduction;
                                effect->debuff_effect.damage_reduction = item.debuff_data.damage_reduction;

                                if (en.HasComponent<CMP::physic>())
                                {
                                    CMP::physic *physic = entityManager.physics_comp.Get(&en);
                                    physic->maxSpeed *= (1.0f - item.debuff_data.speed_reduction);
                                }
                            }
                        }
                    }
                });
        }
    };
} // namespace SYS
