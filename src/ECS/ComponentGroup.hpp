#pragma once
#include "EcsTypes.hpp"
#include <cstdint>
#include <vector>

struct ComponentGroup
{
    int32_t id{};
    const static int MAX_CAPACITY = 512;

    std::vector<EcsTypes::key_type> components{};

    ComponentGroup() { components.reserve(MAX_CAPACITY); }

    // Add component type
    void Internal_AddComponentKey(EcsTypes::key_type key) { components.push_back(key); }

    // Remove component type
    bool Internal_RemoveComponentKey(int id)
    {
        for (int i = 0; i < components.size(); i++)
        {
            if (components[i].id == id)
            {
                components.erase(components.begin() + i);
                return true;
            }
        }
        return false;
    }

    // Get key for a type
    EcsTypes::key_type *GetComponentKeyByIndex(int index)
    {
        if (index < 0 || index >= components.size())
        {
            return nullptr;
        }
        return &components[index];
    }
    EcsTypes::key_type *GetComponentKeyById(int id)
    {
        for (int i = 0; i < components.size(); i++)
        {
            if (components[i].id == id)
            {
                return &components[i];
            }
        }
        return nullptr;
    }
};
