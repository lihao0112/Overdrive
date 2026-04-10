#pragma once
#include "TileEnums.hpp"
#include <string>
#include <vector>
class Tile
{
  public:
    int id{};
    std::vector<int> waypointIds{};
    TileType type{};
    TileShape shape{};
    std::string name{};
    std::string path{};
    Tile() {}
};