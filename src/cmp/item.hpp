#pragma once

#include <string>
#include <cstdint>
#include <optional>

namespace CMP
{
    struct Inventory;
    
    enum class ItemType : uint8_t
    {
        ATTACK,
        SELF_BUFF,
        ENEMY_DEBUFF
    };

    struct ItemAttackData {
        float damage{0.0f};
        float range{0.0f};
        float immobilize_duration{0.0f}; // Tiempo que inmoviliza al jugador
        float disable_engine_duration{0.f};
        float projectile_speed{30.f};
        bool is_homing{false};
        
        constexpr ItemAttackData() = default;
        constexpr ItemAttackData(float dmg, float rng, float immob = 0.0f) 
            : damage(dmg), range(rng), immobilize_duration(immob) {}
    };
    
    struct ItemBuffData {
        float speed_multiplier{1.0f};
        float damage_multiplier{1.0f};
        float defense_multiplier{1.0f};
        
        constexpr ItemBuffData() = default;
        constexpr ItemBuffData(float speed, float dmg, float def) 
            : speed_multiplier(speed), damage_multiplier(dmg), defense_multiplier(def) {}
    };
    
    struct ItemDebuffData {
        float speed_reduction{0.0f};
        float damage_reduction{0.0f};
        float duration{0.0f};
        
        constexpr ItemDebuffData() = default;
        constexpr ItemDebuffData(float speed_red, float dmg_red, float dur) 
            : speed_reduction(speed_red), damage_reduction(dmg_red), duration(dur) {}
    };

    struct Item
    {
        uint32_t id{0};
        std::string name;
        ItemType type{ItemType::SELF_BUFF};
        std::string effect_description;
        float duration{0.0f};
        uint32_t quantity{1};
        bool is_active{false};
        float active_time{0.0f};
        uint32_t shooter_id{0}; // ID del jugador que lanzó el item (para proyectiles)
        uint32_t projectile_id{0}; // ID único del proyectil (para sincronización)
        float cooldown_remaining{0.0f}; // Tiempo restante de cooldown
        float base_cooldown{0.0f}; // Cooldown base del item
        
        union
        {
            ItemAttackData attack_data;
            ItemBuffData buff_data;
            ItemDebuffData debuff_data;
        };
        
        Item(){};
        
        Item(uint32_t item_id, const std::string& item_name, ItemType item_type, 
             const std::string& effect_desc, float item_duration = 0.0f, uint32_t item_quantity = 1,
             float item_cooldown = 0.0f)
            : id(item_id), name(item_name), type(item_type), effect_description(effect_desc),
              duration(item_duration), quantity(item_quantity), is_active(false), active_time(0.0f), 
              shooter_id(0), cooldown_remaining(0.0f), base_cooldown(item_cooldown)
        {
            switch (type) {
                case ItemType::ATTACK:
                    new (&attack_data) ItemAttackData();
                    break;
                case ItemType::SELF_BUFF:
                    new (&buff_data) ItemBuffData();
                    break;
                case ItemType::ENEMY_DEBUFF:
                    new (&debuff_data) ItemDebuffData();
                    break;
            }
        }
        
        // Métodos de conveniencia para cooldown
        bool is_on_cooldown() const { return cooldown_remaining > 0.0f; }
        float get_cooldown_percentage() const { 
            return (base_cooldown > 0.0f) ? (1.0f - cooldown_remaining / base_cooldown) : 0.0f; 
        }
        void start_cooldown() { cooldown_remaining = base_cooldown; }
        void update_cooldown(float delta_time) { 
            if (cooldown_remaining > 0.0f) {
                cooldown_remaining -= delta_time;
                if (cooldown_remaining < 0.0f) cooldown_remaining = 0.0f;
            }
        }
    };
    
    struct ItemPickupComponent {
        uint32_t item_id{0};
        bool can_be_picked_up{true};
        float pickup_radius{1.0f};
        bool is_permanent{false}; // Si es true, el item no se destruye al ser recolectado
    };
    
    struct ItemUsageComponent {
        uint32_t item_id{0};
        int32_t inventory_slot{-1};
        bool use_requested{false};
    };
    
    struct ItemEffectComponent {
        uint32_t source_item_id{0};
        ItemType effect_type{ItemType::SELF_BUFF};
        float remaining_duration{0.0f};
        float base_max_speed{100.0f};
        bool is_immobilized{false}; // Nuevo campo para inmovilización
        bool engine_disabled{false};
        float engine_disabled_duration{0.0f};
        float initial_rotation{0.0f};

        // Variables para el ítem "pinchos"
        float base_turn_speed{0.0f};
        float base_turn_inertia{0.0f};
        
        union {
            struct {
                float speed_multiplier{1.0f};
                float damage_multiplier{1.0f};
                float defense_multiplier{1.0f};
            } buff_effect;
            
            struct {
                float speed_reduction{0.0f};
                float damage_reduction{0.0f};
            } debuff_effect;
            
            struct {
                float immobilize_duration{0.0f};
            } attack_effect;
        };
    };
}
