#pragma once

#include <vector>

#include "../Types/Vector3D.hpp"

namespace SYS
{
    struct RacePositionSystem
    {
        int calculateTotalPlayers(const std::vector<Vector3D> &vehiclePositions) const;

        int calculateRacePositionWithLaps(const Vector3D &playerPos,
                                          const std::vector<Vector3D> &vehiclePositions,
                                          const std::vector<int> &vehicleLaps,
                                          const std::vector<Vector3D> &waypointPositions,
                                          const std::vector<float> *vehicleTrackDistances = nullptr) const;
    };
}
