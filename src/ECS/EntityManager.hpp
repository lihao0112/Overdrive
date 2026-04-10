#pragma once
#include "../cmp/animation.hpp"
#include "../cmp/camara.hpp"
#include "../cmp/colision.hpp"
#include "../cmp/collision_avoidance.hpp"
#include "../cmp/input.hpp"
#include "../cmp/inventory.hpp"
#include "../cmp/item.hpp"
#include "../cmp/percepcion_sensorial.hpp"
#include "../cmp/physic.hpp"
#include "../cmp/render.hpp"
#include "../cmp/seek.hpp"
#include "../cmp/sound.hpp"
#include "../cmp/transform.hpp"
#include "../cmp/waypoint.hpp"
#include "EcsTypes.hpp"
#include "Entity.hpp"
#include "Slotmap.hpp"
#include <cstdint>

const static int32_t HIGH_CAPACITY = 2048;
const static int32_t MEDIUM_CAPACITY = 256;
const static int32_t LOW_CAPACITY = 32;

/// ###################################################################################///
///            IMPORTANTE: Si vas ha crear un componente recuerda                      ///
///            añadirlo en 'GetComponents()'                                           ///
/// ###################################################################################///

struct EntityManager
{

    Slotmap<Entity, HIGH_CAPACITY> entities{};
    Slotmap<CMP::physic, HIGH_CAPACITY> physics_comp{};
    Slotmap<CMP::render, HIGH_CAPACITY> render_comp{};
    Slotmap<CMP::input, LOW_CAPACITY> input_comp{};
    Slotmap<CMP::camara, LOW_CAPACITY> camera_comp{};
    Slotmap<CMP::seek, HIGH_CAPACITY> seek_comp{};
    Slotmap<CMP::sound, MEDIUM_CAPACITY> sound_comp{};
    Slotmap<CMP::listener, MEDIUM_CAPACITY> listener_comp{};
    Slotmap<CMP::animation, MEDIUM_CAPACITY> animation_comp{};
    Slotmap<CMP::waypoint, HIGH_CAPACITY> waypoint_comp{};
    Slotmap<CMP::waypoint_follower, MEDIUM_CAPACITY> waypoint_follower_comp{};
    Slotmap<CMP::colision, HIGH_CAPACITY> collision_comp{};
    Slotmap<CMP::Inventory, LOW_CAPACITY> inventory_comp{};
    Slotmap<CMP::percepcion_sensorial, LOW_CAPACITY> sensorial_perception_comp{};
    Slotmap<CMP::Item, HIGH_CAPACITY> item_comp{};
    Slotmap<CMP::ItemEffectComponent, MEDIUM_CAPACITY> item_effect_comp{};
    Slotmap<CMP::ItemUsageComponent, MEDIUM_CAPACITY> item_usage_comp{};
    Slotmap<CMP::ItemPickupComponent, MEDIUM_CAPACITY> item_pickUp_comp{};
    Slotmap<CMP::circuit, LOW_CAPACITY> circuit_comp{};
    Slotmap<CMP::collision_avoidance, LOW_CAPACITY> collision_avoidance_comp{};
    Slotmap<CMP::transform, HIGH_CAPACITY> transform_comp{};

  private:
    auto GetComponents()
    {
        return std::tie(physics_comp, render_comp, input_comp, camera_comp, seek_comp, sound_comp, listener_comp, animation_comp,
                        waypoint_comp, waypoint_follower_comp, collision_comp, inventory_comp, sensorial_perception_comp, item_comp,
                        item_effect_comp, item_usage_comp, item_pickUp_comp, circuit_comp, collision_avoidance_comp, transform_comp);
    }

  public:
    Entity *AddEntity()
    {
        EcsTypes::key_type key = entities.Add(Entity());
        entities.GetByKey(&key)->id = key.id;
        return entities.GetByKey(&key);
    }
    Entity *GetEntity(int32_t id) { return entities.GetById(id); }
    void RemoveEntity(Entity *&entity)
    {
        if (entity != nullptr)
        {
            for (int i = 0; i < Entity::MAX_SLOTS; i++)
            {
                Entity::ComponentSlot &slot = entity->components[i];
                if (slot.key.id != -1)
                {
                    ComponentsForEach(GetComponents(), [&](auto &slotmap) { slotmap.Unsafe_RemoveFiltered(slot.type, slot.key); });
                }
            }
            entities.Internal_RemoveEntity(entity->id);
            entity = nullptr;
        }
    }
    void Clear()
    {
        ComponentsForEach(GetComponents(), [](auto &slotmap)
        {
            slotmap.Clear();
        });
        entities.Clear();
    }

  private:
    template <typename Tuple, typename Func, std::size_t... I> void tuple_for_each(Tuple &&t, Func &&f, std::index_sequence<I...>)
    {
        (f(std::get<I>(t)), ...); // fold expression (C++17)
    }
    template <typename Tuple, typename Func> void ComponentsForEach(Tuple &&t, Func &&f)
    {
        constexpr std::size_t N = std::tuple_size_v<std::remove_reference_t<Tuple>>;
        tuple_for_each(std::forward<Tuple>(t), std::forward<Func>(f), std::make_index_sequence<N>{});
    }
};
