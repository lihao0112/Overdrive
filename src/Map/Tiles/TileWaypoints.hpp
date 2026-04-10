#pragma once
#include "../../Types/Vector3D.hpp"
#include "TileEnums.hpp"
#include <vector>
class TileWaypoints
{
  public:
    int id{};
    TileType type{};
    TileShape shape{};
    TileSide side{};
    TileOrientation orientation{};
    std::vector<std::string> tilesNames{};
    std::vector<Vector3D> waypoints{};
    TileWaypoints() {}
};