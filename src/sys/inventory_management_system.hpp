#pragma once

#include "../ECS/EntityManager.hpp"
#include "../cmp/inventory.hpp"
#include "../cmp/item.hpp"
#include "../data/items.hpp"
#include <algorithm>

namespace SYS
{
    struct InventoryManagementSystem
    {

        static bool add_item_to_inventory(CMP::Inventory &inventory, const CMP::Item &new_item)
        {
            for (auto &existing_item : inventory.items)
            {
                if (existing_item.id == new_item.id)
                {
                    existing_item.quantity += new_item.quantity;
                    return true;
                }
            }

            if (inventory.items.size() < inventory.max_capacity)
            {
                inventory.items.push_back(new_item);
                return true;
            }

            return false;
        }

        static bool remove_item_from_inventory(CMP::Inventory &inventory, uint32_t item_id, uint32_t quantity = 1)
        {
            for (auto it = inventory.items.begin(); it != inventory.items.end(); ++it)
            {
                if (it->id == item_id)
                {
                    if (it->quantity > quantity)
                    {
                        it->quantity -= quantity;
                    }
                    else
                    {
                        inventory.items.erase(it);
                    }
                    return true;
                }
            }
            return false;
        }

        static bool select_slot(CMP::Inventory &inventory, int32_t slot)
        {
            if (slot >= 0 && static_cast<size_t>(slot) < inventory.items.size())
            {
                inventory.selected_slot = slot;
                return true;
            }
            else if (slot == -1)
            {
                inventory.selected_slot = -1;
                return true;
            }
            return false;
        }

        static CMP::Item *get_selected_item(CMP::Inventory &inventory)
        {
            if (inventory.selected_slot >= 0 && static_cast<size_t>(inventory.selected_slot) < inventory.items.size())
            {
                return &inventory.items[inventory.selected_slot];
            }
            return nullptr;
        }

        static CMP::Item *get_item_by_id(CMP::Inventory &inventory, uint32_t item_id)
        {
            for (auto &item : inventory.items)
            {
                if (item.id == item_id)
                {
                    return &item;
                }
            }
            return nullptr;
        }

        static void cleanup_inventory(CMP::Inventory &inventory)
        {
            inventory.items.erase(std::remove_if(inventory.items.begin(), inventory.items.end(),
                                                 [](const CMP::Item &item) { return item.quantity == 0; }),
                                  inventory.items.end());
        }

        static bool is_inventory_full(const CMP::Inventory &inventory) { return inventory.items.size() >= inventory.max_capacity; }

        static bool is_inventory_empty(const CMP::Inventory &inventory) { return inventory.items.empty(); }

        static size_t get_occupied_slots(const CMP::Inventory &inventory) { return inventory.items.size(); }

        static size_t get_free_slots(const CMP::Inventory &inventory) { return inventory.max_capacity - inventory.items.size(); }

        void update(EntityManager &entityManager)
        {
            entityManager.inventory_comp.ForEach([&](CMP::Inventory &inventory) { cleanup_inventory(inventory); });
        }
    };
} // namespace SYS
