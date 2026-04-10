#pragma once

#include "../Types/Vector3D.hpp"

#include <vector>

struct Entity;
struct EntityManager;
struct ComponentGroup;

namespace NM
{
    struct Modelo;
}

namespace SYS
{
    struct BotSpawnConfig
    {
        Vector3D basePosition{-3.5f, 0.f, 100.f};
        float baseRotation{-90.0f}; // face right by default

        int botCount{7};
        int botsPerRow{4};
        float spacingX{4.0f};
        float spacingZ{7.0f};
        float maxSpeed{120.0f};
        float turnSpeed{1.6f};
        float turnInertia{0.3f};
        int reservedSlotIndex{-1};             // -1: sin reserva. 0..N: slot reservado (por ejemplo, jugador)
        std::vector<int> allowedSlotIndices{}; // Vacio: usar slots secuenciales 0..N
    };

    struct BotSpawnSystem
    {
        void spawnBots(EntityManager &entityManager, const ComponentGroup &waypoints, Entity *primaryBot, NM::Modelo &vehicleModel,
                       const BotSpawnConfig &config, const std::vector<Vector3D> &spawnPositions) const;
    };
} // namespace SYS
