#include "racepositionsystem.hpp"

#include <algorithm>
#include <cmath>

namespace SYS
{
    namespace
    {
        struct TrackMetrics
        {
            std::vector<float> prefixLengths;
            float totalLength{0.0f};
        };

        TrackMetrics buildTrackMetrics(const std::vector<Vector3D> &waypointPositions)
        {
            TrackMetrics metrics;
            metrics.prefixLengths.resize(waypointPositions.size(), 0.0f);

            for (size_t i = 0; i < waypointPositions.size(); ++i)
            {
                const Vector3D &a = waypointPositions[i];
                const Vector3D &b = waypointPositions[(i + 1) % waypointPositions.size()];
                if (i > 0)
                {
                    metrics.prefixLengths[i] = metrics.totalLength;
                }

                float segDx = b.x_ - a.x_;
                float segDz = b.z_ - a.z_;
                metrics.totalLength += std::sqrt(segDx * segDx + segDz * segDz);
            }

            return metrics;
        }

        float computeDistanceAlongTrack(const Vector3D &pos,
                                        const std::vector<Vector3D> &waypointPositions,
                                        const TrackMetrics &metrics)
        {
            if (waypointPositions.size() < 2 || metrics.totalLength <= 0.001f)
            {
                return 0.0f;
            }

            float bestDistSq = 0.0f;
            float bestAlong = 0.0f;
            bool hasBest = false;

            for (size_t i = 0; i < waypointPositions.size(); ++i)
            {
                const Vector3D &a = waypointPositions[i];
                const Vector3D &b = waypointPositions[(i + 1) % waypointPositions.size()];

                float abx = b.x_ - a.x_;
                float abz = b.z_ - a.z_;
                float apx = pos.x_ - a.x_;
                float apz = pos.z_ - a.z_;

                float abLenSq = abx * abx + abz * abz;
                if (abLenSq <= 0.0001f)
                {
                    continue;
                }

                float t = (apx * abx + apz * abz) / abLenSq;
                t = std::clamp(t, 0.0f, 1.0f);

                float projX = a.x_ + abx * t;
                float projZ = a.z_ + abz * t;
                float dx = pos.x_ - projX;
                float dz = pos.z_ - projZ;
                float distSq = dx * dx + dz * dz;

                float segLength = std::sqrt(abLenSq);
                float along = metrics.prefixLengths[i] + segLength * t;

                if (!hasBest || distSq < bestDistSq)
                {
                    bestDistSq = distSq;
                    bestAlong = along;
                    hasBest = true;
                }
            }

            if (!hasBest)
            {
                return 0.0f;
            }

            return std::clamp(bestAlong, 0.0f, metrics.totalLength);
        }
    }

    int RacePositionSystem::calculateTotalPlayers(const std::vector<Vector3D> &vehiclePositions) const
    {
        return std::max(1, static_cast<int>(vehiclePositions.size()));
    }

    int RacePositionSystem::calculateRacePositionWithLaps(const Vector3D &playerPos,
                                                          const std::vector<Vector3D> &vehiclePositions,
                                                          const std::vector<int> &vehicleLaps,
                                                          const std::vector<Vector3D> &waypointPositions,
                                                          const std::vector<float> *vehicleTrackDistances) const
    {
        if (vehiclePositions.size() <= 1 || waypointPositions.size() < 2)
        {
            return 1;
        }

        if (vehicleLaps.size() != vehiclePositions.size())
        {
            return 1;
        }

        const TrackMetrics track = buildTrackMetrics(waypointPositions);
        if (track.totalLength <= 0.001f)
        {
            return 1;
        }

        const bool hasProvidedDistances = (vehicleTrackDistances != nullptr) &&
                                          (vehicleTrackDistances->size() == vehiclePositions.size());

        float playerDistance = computeDistanceAlongTrack(playerPos, waypointPositions, track);
        if (hasProvidedDistances && (*vehicleTrackDistances)[0] >= 0.0f)
        {
            playerDistance = std::clamp((*vehicleTrackDistances)[0], 0.0f, track.totalLength);
        }
        int playerLaps = vehicleLaps[0];
        
        float playerScore = static_cast<float>(playerLaps) * track.totalLength + playerDistance;

        int betterVehicles = 0;
        for (size_t i = 1; i < vehiclePositions.size(); ++i)
        {
            int vehicleLapsCount = vehicleLaps[i];
            float otherDistance = computeDistanceAlongTrack(vehiclePositions[i], waypointPositions, track);
            if (hasProvidedDistances && (*vehicleTrackDistances)[i] >= 0.0f)
            {
                otherDistance = std::clamp((*vehicleTrackDistances)[i], 0.0f, track.totalLength);
            }
            float otherScore = static_cast<float>(vehicleLapsCount) * track.totalLength + otherDistance;

            // Pequeno margen para evitar oscilacion de puestos por ruido de posicion de red.
            if (otherScore > playerScore + 0.25f)
            {
                ++betterVehicles;
            }
        }

        int position = 1 + betterVehicles;
        int totalPlayers = static_cast<int>(vehiclePositions.size());
        if (position > totalPlayers)
        {
            position = totalPlayers;
        }
        return std::max(1, position);
    }
}