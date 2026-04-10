#pragma once

#include "../cmp/item.hpp"
#include <vector>
#include <random>
#include <algorithm>

namespace DATA
{
    // Clase para gestionar items predefinidos
    class ItemLibrary
    {
    public:
        // Items predefinidos - Solo 3 items usables
        static CMP::Item create_speed_boost()
        {
            CMP::Item item(1, "Speed boost", CMP::ItemType::SELF_BUFF, 
                          "Aumenta la velocidad del vehículo en un 50% durante 7 segundos", 7.0f, 1, 8.0f);
            item.buff_data.speed_multiplier = 1.5f;
            item.buff_data.damage_multiplier = 1.0f;
            item.buff_data.defense_multiplier = 1.0f;
            return item;
        }
        
        static CMP::Item create_immobilizer_missile()
        {
            CMP::Item item(2, "EMP rocket", CMP::ItemType::ATTACK,
                          "Launches a guided missile that targets a nearby enemy and disables his engine for 5 secs", 0.0f, 1, 12.0f);
            item.attack_data.damage = 10.0f;
            item.attack_data.range = 200.0f; // Aumentado de 100 a 200
            item.attack_data.immobilize_duration = 5.0f;
            return item;
        }
        
        static CMP::Item create_bouncing_debuff()
        {
            CMP::Item item(3, "Bounce orb debuff", CMP::ItemType::ENEMY_DEBUFF,
                          "Launches an orb that bounces on surfaces and reduces enemies speed on collision", 0.0f, 1, 10.0f);
            item.debuff_data.speed_reduction = 0.6f;
            item.debuff_data.damage_reduction = 0.0f;
            item.debuff_data.duration = 4.0f;
            return item;
        }

        static CMP::Item create_jabon()
        {
            // ID 4, Nombre, Tipo ATTACK, Descripción, Duración efecto (3s), Cantidad (1), Cooldown (5s)
            CMP::Item item(4, "Soap", CMP::ItemType::ATTACK, 
                        "Drops a soap at your back. When hit the vehicle will lose control for 3 secs", 3.0f, 1, 5.0f);
            
            item.attack_data.damage = 0.0f;
            item.attack_data.range = 2.0f; // Radio de activación en el suelo
            item.attack_data.immobilize_duration = 3.0f; // Tiempo de pérdida de control
            
            return item;
        }

        static CMP::Item create_emp()
        {
            CMP::Item item{};
            item.id = 5;
            item.name = "EMP";
            item.type = CMP::ItemType::ATTACK;

            item.attack_data.disable_engine_duration = 5.0f;
            item.attack_data.projectile_speed = 40.0f;
            item.attack_data.is_homing = true;

            return item;
        }

        static CMP::Item create_speed_booster_stack()
        {
            CMP::Item item(
                6, // ID nuevo (no usado)
                "Velocity boost",
                CMP::ItemType::SELF_BUFF,
                "Permanently increases maximum speed by 1% (stacks up to 10) and refills nitro",
                0.0f, // NO duración
                1,
                0.0f // sin cooldown
            );

            return item;
        }

        static CMP::Item create_spikes()
        {
            CMP::Item item(
                7,
                "Spikes",
                CMP::ItemType::ATTACK,
                "Places spikes on the ground that reduce speed and control for 7 secs",
                0.0f,   // duración del item (no es buff activo)
                1,
                5.0f    // cooldown
            );

            // NO hace daño
            item.attack_data.damage = 0.0f;

            // Radio de activación (colisión)
            item.attack_data.range = 2.5f;

            // Duración del efecto al jugador
            item.attack_data.immobilize_duration = 0.0f; // no inmoviliza

            return item;
        }

        static CMP::Item create_tnt()
        {
            CMP::Item item(
                8, // ID nuevo (no usado)
                "TNT",
                CMP::ItemType::ATTACK,
                "Explosive trap that launches the player into the air and disables their engine for 5 secs",
                30.0f, // vida en el mundo
                1,
                0.0f // sin cooldown
            );

            // efecto
            item.attack_data.disable_engine_duration = 5.0f;

            return item;
        }
        
        // Método para obtener un item por ID
        static CMP::Item get_item_by_id(uint32_t id)
        {
            switch (id)
            {
                case 1: return create_speed_boost();
                case 2: return create_immobilizer_missile();
                case 3: return create_bouncing_debuff();
                case 4: return create_jabon();
                case 5: return create_emp();
                case 7: return create_spikes();
                case 8: return create_tnt();
                default: return create_speed_boost();
            }
        }
        
        // Método para obtener todos los items disponibles
        static std::vector<CMP::Item> get_all_items()
        {
            return {
                create_speed_boost(),
                create_immobilizer_missile(),
                create_bouncing_debuff(),
                create_jabon(),
                create_emp(),
                create_speed_booster_stack(),
                create_spikes(),
                create_tnt()
            };
        }
        
        // Método para obtener items por tipo
        static std::vector<CMP::Item> get_items_by_type(CMP::ItemType type)
        {
            std::vector<CMP::Item> result;
            auto all_items = get_all_items();
            
            for (const auto& item : all_items)
            {
                if (item.type == type)
                {
                    result.push_back(item);
                }
            }
            
            return result;
        }
        
        // Estructura para definir probabilidades de items
        struct ItemProbability {
            uint32_t item_id;
            float probability; // Probabilidad relativa (no necesariamente suma 1.0)
        };
        
        // Obtener las probabilidades por defecto para los items
        static std::vector<ItemProbability> get_default_probabilities()
        {
            return {
                {1, 20.0f}, // Boost de Velocidad
                {2, 15.0f}, // Misil Paralizante
                {3, 15.0f}, // Orbe Rebote Debuff
                {4, 15.0f}, // Jabón
                {5, 10.0f}, // EMP
                {6, 10.0f}, // Booster de Velocidad
                {7, 10.0f}, // Pinchos
                {8, 5.0f}   // TNT
            };
        }
        
        // Método para obtener un item aleatorio basado en probabilidades
        static CMP::Item get_random_item(const std::vector<ItemProbability>& probabilities = get_default_probabilities())
        {
            static std::random_device rd;
            static std::mt19937 gen(rd());
            
            // Calcular la suma total de probabilidades
            float total_probability = 0.0f;
            for (const auto& prob : probabilities) {
                total_probability += prob.probability;
            }
            
            // Generar un número aleatorio entre 0 y total_probability
            std::uniform_real_distribution<float> dist(0.0f, total_probability);
            float random_value = dist(gen);
            
            // Seleccionar el item basado en la probabilidad acumulada
            float cumulative_probability = 0.0f;
            for (const auto& prob : probabilities) {
                cumulative_probability += prob.probability;
                if (random_value <= cumulative_probability) {
                    return get_item_by_id(prob.item_id);
                }
            }
            
            // Por si acaso, devolver el primer item
            return get_item_by_id(probabilities[0].item_id);
        }
        
        // Método para obtener múltiples items aleatorios
        static std::vector<CMP::Item> get_random_items(int count, const std::vector<ItemProbability>& probabilities = get_default_probabilities())
        {
            std::vector<CMP::Item> result;
            result.reserve(count);
            
            for (int i = 0; i < count; ++i) {
                result.push_back(get_random_item(probabilities));
            }
            
            return result;
        }
    };
}
