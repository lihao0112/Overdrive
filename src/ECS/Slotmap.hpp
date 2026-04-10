#pragma once
#include "ComponentGroup.hpp"
#include "EcsTypes.hpp"
#include "Entity.hpp"
#include <array>
#include <cstdint>
#include <stdexcept>
#include <typeinfo>
#include <utility>

template <typename DataType, std::size_t Capacity> struct Slotmap
{
    using value_type = DataType;
    EcsTypes::key_type Add(value_type &&newComponent)
    {
        for (int i = 0; i < count + 1; i++)
        {
            if (!active[i])
            {
                data[i] = std::move(newComponent);
                identifiers[i] = {id_gen, i};
                active[i] = true;
                id_gen++;
                count++;
                return identifiers[i];
            }
        }
        return {};
    }
    EcsTypes::key_type Add(const value_type &newComponent)
    {
        for (int i = 0; i < count + 1; i++)
        {
            if (!active[i])
            {
                data[i] = newComponent;
                identifiers[i] = {id_gen, i};
                active[i] = true;
                id_gen++;
                count++;
                return identifiers[i];
            }
        }
        return {};
    }
    EcsTypes::key_type Add(Entity *entity, value_type &&newComponent)
    {
        EcsTypes::key_type componentKey = Add(std::move(newComponent));
        if (entity)
        {
            if (!entity->Internal_AddComponentKey<decltype(newComponent)>(componentKey))
            {
                throw std::out_of_range("\nERROR ECS: Limite de componentes alcanzado."
                                        "\nENDPOINT: 'entityManager.<tipo_componente>.Add(<entidad>, <componente>)'."
                                        "\nDESCRIPCIÓN: Una entidad solo puede tener " +
                                        std::to_string(Entity::MAX_SLOTS) +
                                        " componentes. Puedes aumentar esta cantidad modificando 'Entity::MAX_SLOTS' en Entity.hpp");
            }
        }
        return componentKey;
    }
    EcsTypes::key_type Add(Entity *entity, const value_type &newComponent)
    {
        EcsTypes::key_type componentKey = Add(newComponent);
        if (entity)
        {
            if (!entity->Internal_AddComponentKey<decltype(newComponent)>(componentKey))
            {
                throw std::out_of_range("\nERROR ECS: Limite de componentes alcanzado."
                                        "\nENDPOINT: 'entityManager.<tipo_componente>.Add(<entidad>, <componente>)'."
                                        "\nDESCRIPCIÓN: Una entidad solo puede tener " +
                                        std::to_string(Entity::MAX_SLOTS) +
                                        " componentes. Puedes aumentar esta cantidad modificando 'Entity::MAX_SLOTS' en Entity.hpp");
            }
        }
        return componentKey;
    }
    void AddToGroup(ComponentGroup &componentGroup, value_type &&newComponent)
    {
        EcsTypes::key_type componentKey = Add(std::move(newComponent));
        componentGroup.Internal_AddComponentKey(componentKey);
    }
    void AddToGroup(ComponentGroup &componentGroup, const value_type &newComponent)
    {
        EcsTypes::key_type componentKey = Add(newComponent);
        componentGroup.Internal_AddComponentKey(componentKey);
    }
    void Clear()
    {
        // Reset all stored data
        for (std::size_t i = 0; i < Capacity; ++i)
        {
            data[i] = value_type{};
            identifiers[i] = EcsTypes::key_type{};
            active[i] = false;
        }

        // Reset counters
        count = 0;
        id_gen = 0;
    }
    void Unsafe_Remove(EcsTypes::key_type *key)
    {
        value_type *component = GetByKey(key);
        if (component != nullptr)
        {
            Internal_Remove(key, false);
        }
    }
    void Unsafe_Remove(int32_t id)
    {
        EcsTypes::key_type *componentKey = GetKey(id);
        Internal_Remove(componentKey, false);
    }
    void Unsafe_RemoveFiltered(const std::type_info *type, EcsTypes::key_type &key)
    {
        if (type != &typeid(value_type))
        {
            return;
        }
        // EcsTypes::key_type *componentKey = GetKey(id);
        Internal_Remove(&key, false);
    }
    void Remove(Entity *component_entity)
    {
        if (component_entity == nullptr)
        {
            return;
        }
        EcsTypes::key_type *key = component_entity->GetComponentKey<value_type>();
        Internal_Remove(key, false);
        component_entity->Internal_RemoveComponentKey<value_type>();
    }
    void Internal_RemoveEntity(int32_t id)
    {
        EcsTypes::key_type *componentKey = GetKey(id);
        Internal_Remove(componentKey, true);
    }
    /*[[nodiscard]] value_type *GetByKey(EcsTypes::key_type &key)
    {
        // check for invalid key
        if (key.id == -1)
        {
            return nullptr;
        }
        // Check index validity
        if (key.index >= count || identifiers[key.index].id != key.id)
        {
            // search for the key
            for (int i = 0; i < count; i++)
            {
                if (key.id == identifiers[i].id)
                {
                    key.index = i;
                    return &data[i];
                }
            }
            key.id = -1;
            return nullptr; // key not found
        }
        return &data[key.index];
    }*/
    [[nodiscard]] value_type *GetByKey(EcsTypes::key_type *key)
    {
        // check for invalid key
        if (key == nullptr || key->id == -1)
        {
            return nullptr;
        }
        // Check index validity
        if (key->index >= count || identifiers[key->index].id != key->id)
        {
            // search for the key
            for (int i = 0; i < count; i++)
            {
                if (key->id == identifiers[i].id)
                {
                    key->index = i;
                    return &data[key->index];
                }
            }
            key->id = -1;
            return nullptr; // key not found
        }
        return &data[key->index];
    }
    [[nodiscard]] value_type *GetByKey(EcsTypes::key_type key)
    {
        // check for invalid key
        if (key.id == -1)
        {
            return nullptr;
        }
        // Check index validity
        if (key.index >= count || identifiers[key.index].id != key.id)
        {
            // search for the key
            for (int i = 0; i < count; i++)
            {
                if (key.id == identifiers[i].id)
                {
                    // key.index = i;
                    return &data[key.index];
                }
            }
            // key.id = -1;
            return nullptr; // key not found
        }
        return &data[key.index];
    }
    [[nodiscard]] value_type *Get(Entity *component_entity)
    {
        // check for invalid key
        if (component_entity == nullptr || component_entity->id == -1)
        {
            return nullptr;
        }
        // Check index validity
        EcsTypes::key_type *key = component_entity->GetComponentKey<value_type>();
        if (key == nullptr)
        {
            return nullptr;
        }
        if (key->index >= count || identifiers[key->index].id != key->id)
        {
            // search for the key
            for (int i = 0; i < count; i++)
            {
                if (key->id == identifiers[i].id)
                {
                    key->index = identifiers[i].index;
                    return &data[key->index];
                }
            }
            key->index = -1;
            return nullptr; // key not found
        }
        return &data[key->index];
    }
    [[nodiscard]] value_type *GetById(int32_t id)
    {
        // check for invalid id
        if (id == -1)
        {
            return nullptr;
        }
        // search for the id
        for (int i = 0; i < count; i++)
        {
            if (id == identifiers[i].id)
            {
                return &data[i];
            }
        }
        return nullptr; // id not found
    }
    [[nodiscard]] EcsTypes::key_type *GetKey(int32_t id)
    {
        // check for invalid id
        if (id == -1)
        {
            return nullptr;
        }
        // search for the id
        for (int i = 0; i < count; i++)
        {
            if (id == identifiers[i].id)
            {
                return &identifiers[i];
            }
        }
        return nullptr; // id not found
    }
    template <typename Func> void ForEach(Func &&fn)
    {
        for (int32_t i = 0; i < count; i++)
        {
            if (active[i])
            {
                fn(data[i]);
            }
        }
    }

  private:
    EcsTypes::index_type count{};
    EcsTypes::id_gen_type id_gen{};
    std::array<value_type, Capacity> data{};
    std::array<EcsTypes::key_type, Capacity> identifiers{};
    std::array<bool, Capacity> active{};
    void Internal_Remove(EcsTypes::key_type *componentKey, bool ignoreEntityCheck)
    {
        if (componentKey == nullptr)
        {
            return;
        }
        if (!ignoreEntityCheck && typeid(value_type) == typeid(Entity))
        {
            throw std::logic_error("La entidad no puede ser eliminada en el Slotmap, usa RemoveEntity() del Entity_Manager");
            return;
        }

        data[componentKey->index] = value_type{};
        active[componentKey->index] = false;
        identifiers[componentKey->index] = EcsTypes::key_type{};
        int last = -1;
        for (int i = 0; i < count; i++)
        {
            if (active[i])
            {
                last = i;
            }
        }
        if (last == -1)
        {
            count = 0;
        }
        else
        {
            count = last + 1;
        }
    }
};
