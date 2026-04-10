#pragma once

// Configuración centralizada para el sistema de ítems
// Este archivo define las dependencias y configuraciones del sistema de ítems


#include "inventory_management_system.hpp"
#include "item_effect_system.hpp"
#include "item_pickup_system.hpp"
#include "item_usage_system.hpp"
#include "projectile_system.hpp"

namespace SYS
{
    // Configuración del sistema de ítems
    struct ItemSystemConfig
    {
        // Referencias a los subsistemas
        InventoryManagementSystem& inventorySystem;
        ItemUsageSystem& usageSystem;
        ItemEffectSystem& effectSystem;
        ItemPickupSystem& pickupSystem;
        ProjectileSystem& projectileSystem;
        
        // Configuración de actualización
        float updateInterval = 0.016f; // ~60 FPS
        
        // Flags de funcionalidad
        bool enableProjectileCollisionAvoidance = true;
        bool enableItemEffects = true;
        bool enableInventoryManagement = true;
        bool enableItemPickup = true;
        
        ItemSystemConfig(
            InventoryManagementSystem& inv,
            ItemUsageSystem& use,
            ItemEffectSystem& eff,
            ItemPickupSystem& pick,
            ProjectileSystem& proj)
            : inventorySystem(inv)
            , usageSystem(use)
            , effectSystem(eff)
            , pickupSystem(pick)
            , projectileSystem(proj)
        {}
    };
    
    // Factory para crear configuraciones por defecto
    struct ItemSystemFactory
    {
        static ItemSystemConfig create_default_config()
        {
            static InventoryManagementSystem invSystem;
            static ItemUsageSystem useSystem;
            static ItemEffectSystem effSystem;
            static ItemPickupSystem pickSystem;
            static ProjectileSystem projSystem;
            
            return ItemSystemConfig(invSystem, useSystem, effSystem, pickSystem, projSystem);
        }
    };
}