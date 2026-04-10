#include "botspawnsystem.hpp"

#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../Models/ModelLib.h"
#include "../cmp/collision_avoidance.hpp"
#include "../cmp/colision.hpp"
#include "../cmp/percepcion_sensorial.hpp"
#include "../cmp/physic.hpp"
#include "../cmp/render.hpp"
#include "../cmp/seek.hpp"
#include "../cmp/transform.hpp"
#include "../cmp/waypoint.hpp"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace SYS
{
    void BotSpawnSystem::spawnBots(EntityManager &entityManager,
                                   const ComponentGroup &waypoints,
                                   Entity *primaryBot,
                                   NM::Modelo &vehicleModel,
                                   const BotSpawnConfig &config,
                                   const std::vector<Vector3D> &spawnPositions) const
    {
        if (!primaryBot || spawnPositions.empty())
        {
            return;
        }

        int botCount = std::max(1, config.botCount);
        botCount = std::min(botCount, static_cast<int>(spawnPositions.size()));

        std::vector<Entity *> bots;
        bots.reserve(static_cast<size_t>(botCount));
        bots.push_back(primaryBot);

        for (int i = 1; i < botCount; ++i)
        {
            bots.push_back(entityManager.AddEntity());
        }

        for (int i = 0; i < botCount; ++i)
        {
            const Vector3D startPosition = spawnPositions[static_cast<size_t>(i)];

            int botStartWaypoint = 0;
            bool hasNearestWaypoint = false;
            float nearestDistanceSq = 0.f;

            for (size_t wpIndex = 0; wpIndex < waypoints.components.size(); ++wpIndex)
            {
                CMP::waypoint *waypoint = entityManager.waypoint_comp.GetByKey(waypoints.components.at(wpIndex));
                if (!waypoint)
                {
                    continue;
                }

                float distanceSq = startPosition.DistanceSq(waypoint->position);
                if (!hasNearestWaypoint || distanceSq < nearestDistanceSq)
                {
                    nearestDistanceSq = distanceSq;
                    botStartWaypoint = static_cast<int>(wpIndex);
                    hasNearestWaypoint = true;
                }
            }

            Vector3D initialSeekTarget = startPosition;
            if (hasNearestWaypoint)
            {
                botStartWaypoint = (botStartWaypoint + 1) % static_cast<int>(waypoints.components.size());
                CMP::waypoint *startWaypoint =
                    entityManager.waypoint_comp.GetByKey(waypoints.components.at(static_cast<size_t>(botStartWaypoint)));
                if (startWaypoint)
                {
                    initialSeekTarget = startWaypoint->position;
                }
            }

            unsigned int botColor = (i == 0) ? 0x000000FF : 0x2A2A2AFF;

            int profile = i % 3;
            float profileMaxSpeedScale = 1.0f;
            float profileTurnSpeedScale = 1.0f;
            float profileVision = 60.f;
            float profileAggression = 1.0f;
            float profileCatchup = 1.0f;
            float profileAvoidDistance = 20.f;
            float profileImpatienceThreshold = 3.0f; // Umbral de impaciencia (segundos)
            float profileMaxPatience = 5.0f; // Paciencia máxima

            if (profile == 0) // Perfil agresivo
            {
                profileMaxSpeedScale = 1.08f;
                profileTurnSpeedScale = 1.06f;
                profileVision = 70.f;
                profileAggression = 1.25f;
                profileCatchup = 1.15f;
                profileAvoidDistance = 22.f;
                profileImpatienceThreshold = 2.0f; // Más impaciente
                profileMaxPatience = 4.0f;
            }
            else if (profile == 2) // Perfil defensivo
            {
                profileMaxSpeedScale = 0.94f;
                profileTurnSpeedScale = 0.92f;
                profileVision = 56.f;
                profileAggression = 0.82f;
                profileCatchup = 0.90f;
                profileAvoidDistance = 18.f;
                profileImpatienceThreshold = 4.0f; // Más paciente
                profileMaxPatience = 7.0f;
            }
            else // Perfil balanceado (profile == 1)
            {
                profileImpatienceThreshold = 3.0f;
                profileMaxPatience = 5.0f;
            }

            CMP::render botRender = CMP::render{
                .model{&vehicleModel},
                .scale{1.f, 1.f, 1.f},
                .color{botColor},
                .position{startPosition}
            };

            CMP::physic botPhysic = CMP::physic{
                .position = startPosition,
                .axis_of_rotation = {0.f, 1.f, 0.f},
                .speed = {0.f, 0.f, 0.f},
                .acceleration = {0.f, 0.f, 0.f},
                .force = {0.f, 0.f, 0.f},
                .rotation = config.baseRotation,
                .friction = 1.1f,
                .mass = 1.0f,
                .maxSpeed = config.maxSpeed * profileMaxSpeedScale,
                .turnSpeed = config.turnSpeed * profileTurnSpeedScale,
                .turnInertia = config.turnInertia,
                .currentTurn = 0.f
            };

            CMP::colision botCollision = CMP::colision{
                .collisionRadiusX = 1.6f,
                .collisionRadiusY = 0.8f,
                .collisionRadiusZ = 3.0f,
                .colliderOffset = {0.f, 1.f, 1.7f}
            };

            CMP::seek botSeek = CMP::seek{.seekPosition{initialSeekTarget}};
            CMP::percepcion_sensorial botSensor = CMP::percepcion_sensorial{.campoVision = profileVision, .longitud = 50};
            CMP::waypoint_follower botFollower = CMP::waypoint_follower{
                .current_waypoint = botStartWaypoint,
                .speed = 0.3f,
                .arrival_distance = 10.f,
                .loop = true,
                .active = true,
                .show_debug = true
            };

            CMP::collision_avoidance botAvoidance =
                CMP::collision_avoidance{
                    .avoid_position{0, 0, 0},
                    .target_speed{0, 0, 0},
                    .colide_distance{profileAvoidDistance},
                    .distance{0.0f},
                    .evade{false},
                    .evade_side{0.f},
                    .targetSideOnly{false},
                    .aggression{profileAggression},
                    .catchupBias{profileCatchup},
                    .lateralMemory{0.f},
                    .cruiseSide{((i & 1) == 0) ? 1.f : -1.f},
                    .overtakeLockFrames{0},
                    .yieldFrames{0},
                    .patienceTimer{0.f},
                    .impatienceThreshold{profileImpatienceThreshold},
                    .maxPatience{profileMaxPatience}
                };

            entityManager.render_comp.Add(bots[i], botRender);
            entityManager.physics_comp.Add(bots[i], botPhysic);
            entityManager.transform_comp.Add(bots[i], CMP::transform{});
            entityManager.collision_comp.Add(bots[i], botCollision);
            entityManager.seek_comp.Add(bots[i], botSeek);
            entityManager.sensorial_perception_comp.Add(bots[i], botSensor);
            entityManager.waypoint_follower_comp.Add(bots[i], botFollower);
            entityManager.collision_avoidance_comp.Add(bots[i], botAvoidance);
        }
    }
}