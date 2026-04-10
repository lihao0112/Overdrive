#pragma once

#include "item.hpp"
#include <vector>
#include <cstdint>

namespace CMP
{
    struct Inventory
    {
        static constexpr uint32_t MAX_SLOTS = 3;
        
        std::vector<Item> items;
        int32_t selected_slot{-1};
        uint32_t max_capacity{MAX_SLOTS};
    };
}
