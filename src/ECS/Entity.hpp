#pragma once
#include "EcsTypes.hpp"
#include <cstdint>
#include <stdexcept>
#include <typeinfo>

struct Entity
{
    int32_t id{};
    const static int MAX_SLOTS = 16;

    struct ComponentSlot
    {
        const std::type_info *type{nullptr};
        EcsTypes::key_type key{};
    };

    ComponentSlot components[MAX_SLOTS]{};

    // Add component type
    template <typename T> bool Internal_AddComponentKey(EcsTypes::key_type key)
    {
        for (int i = 0; i < MAX_SLOTS; i++)
        {
            if (components[i].type == &typeid(T))
            {
                throw std::out_of_range("\nERROR ECS: Entidad con componente duplicado."
                                       "\nENDPOINT: 'entityManager.<tipo_componente>.Add(<entidad>, <componente>)'."
                                       "\nDESCRIPCIÓN: Una entidad solo puede tener un componente de cada tipo.");
            }
        }
        for (int i = 0; i < MAX_SLOTS; i++)
        {
            if (components[i].key.id == -1) // empty slot
            {
                components[i].type = &typeid(T); // save the type
                components[i].key = key;
                return true;
            }
        }
        return false; // no empty slot
    }

    // Remove component type
    template <typename T> bool Internal_RemoveComponentKey()
    {
        for (int i = 0; i < MAX_SLOTS; i++)
        {
            if (components[i].key.id != -1 && components[i].type == &typeid(T))
            {
                components[i].type = {};
                components[i].key.id = -1;
                return true;
            }
        }
        return false;
    }

    // Get key for a type
    template <typename T> EcsTypes::key_type *GetComponentKey()
    {
        for (int i = 0; i < MAX_SLOTS; i++)
        {
            if (components[i].key.id != -1 && components[i].type == &typeid(T))
            {
                return &components[i].key;
            }
        }
        return nullptr;
    }

    // Check if entity has a type
    template <typename T> bool HasComponent() { return GetComponentKey<T>() != nullptr; }

    // Check for a pair of types
    template <typename T, typename U> bool HasComponentPair() { return HasComponent<T>() && HasComponent<U>(); }
    
    // Check for three types
    template <typename T, typename U, typename V> bool HasComponentTriplet() { return HasComponent<T>() && HasComponent<U>() && HasComponent<V>(); }
};

