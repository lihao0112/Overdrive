#pragma once
#include "../../Models/ModelInstance.h"
#include "../../Models/ModelLib.h"
#include "../../Types/Vector2Int.h"
#include "../../Types/Vector3D.hpp"
#include "../Tiles/Tile.hpp"
#include "../Tiles/TileEnums.hpp"
#include "../Tiles/TileWaypoints.hpp"
#include <algorithm>
#include <array>
#include <exception>
#include <filesystem>
#include <map>
#include <optional>
#include <vector>
#include <random>

namespace fs = std::filesystem;

#include "../../ECS/EntityManager.hpp"

#include "../../ECS/Entity.hpp"

class ModelInstance;

class MapManager
{
  public:
    struct GridTile
    {
        int id{}, index{};
        bool active{}, isHighway{}, isStart{}, isSpawned{}, isSet{}, isIntersection{};
        int pathIndex{-1}, secondaryPathIndex{-1};
        float rotation{};
        Vector2Int position{};
        GridTile(int id, int index, Vector2Int position, float rotation) : id(id), index(index), position(position), rotation(rotation)
        {
        }
    };
    Vector2Int position, size;
    std::map<int, TileWaypoints> tilesWP;
    std::map<int, Tile> tiles;
    std::vector<GridTile> gridTiles;
    std::vector<Vector3D> roadPath;
    std::vector<float> roadPathWidth;
    std::vector<Vector3D> checkpointsPositions{};
    MapManager(Vector2Int position, Vector2Int size, uint32_t seed = 0);
    void Clear();
    ComponentGroup Load(EntityManager &entityManager, ModelLib &modelLib, int mapId = 0);
    
    // Función para obtener un número aleatorio determinista
    int GetRandomInt(int min, int max);
    
  private:
    std::mt19937 rng; // RNG interno para generación procedural determinista

  private:
    bool startTileDeclared{};
    std::vector<Vector3D> TransformWaypoints(const std::vector<Vector3D> &localPoints, float rotationYDegrees,
                                             const Vector3D &worldPosition, bool invertedX = false, bool invertedZ = false);
    void RemoveDuplicates(std::vector<Vector3D> &points, std::vector<float> &widths, float minDistance)
    {
        std::vector<Vector3D> resultPoints;
        std::vector<float> resultWidths;
        float minDistSq = minDistance * minDistance;

        for (int i = 0; i < points.size(); i++)
        {
            bool duplicate = false;
            const Vector3D &p = points.at(i);
            float s = widths.at(i);
            for (const auto &r : resultPoints)
            {
                if (p.DistanceSq(r) < minDistSq)
                {
                    duplicate = true;
                    break;
                }
            }

            if (!duplicate)
            {
                resultPoints.push_back(p);
                resultWidths.push_back(s);
            }
        }
        points = resultPoints;
        widths = resultWidths;
    }
    void RemoveDuplicates(std::vector<Vector3D> &points, float minDistance)
    {
        std::vector<Vector3D> resultPoints;
        float minDistSq = minDistance * minDistance;

        for (int i = 0; i < points.size(); i++)
        {
            bool duplicate = false;
            const Vector3D &p = points.at(i);

            for (const auto &r : resultPoints)
            {
                if (p.DistanceSq(r) < minDistSq)
                {
                    duplicate = true;
                    break;
                }
            }

            if (!duplicate)
            {
                resultPoints.push_back(p);
            }
        }

        points = resultPoints;
    }
    void OrderLoopPath(std::vector<Vector3D> &points, std::vector<float> &widths)
    {
        if (points.size() < 3)
            return;

        std::vector<Vector3D> orderedPoints;
        std::vector<float> orderedWidths;
        std::vector<bool> used(points.size(), false);

        // Start from first point
        orderedPoints.push_back(points[0]);
        used[0] = true;

        for (size_t i = 1; i < points.size(); ++i)
        {
            const Vector3D &last = orderedPoints.back();

            float bestDist = std::numeric_limits<float>::max();
            int bestIndex = -1;

            for (size_t j = 0; j < points.size(); ++j)
            {
                if (used[j])
                    continue;

                float d = last.DistanceSq(points[j]);
                if (d < bestDist)
                {
                    bestDist = d;
                    bestIndex = static_cast<int>(j);
                }
            }

            used[bestIndex] = true;
            orderedPoints.push_back(points[bestIndex]);
            orderedWidths.push_back(widths[bestIndex]);
        }
        points = orderedPoints;
        widths = orderedWidths;
    }
    void OrderLoopPath(std::vector<Vector3D> &points)
    {
        if (points.size() < 3)
            return;

        std::vector<Vector3D> orderedPoints;
        std::vector<bool> used(points.size(), false);

        // Start from first point
        orderedPoints.push_back(points[0]);
        used[0] = true;

        for (size_t i = 1; i < points.size(); ++i)
        {
            const Vector3D &last = orderedPoints.back();

            float bestDist = std::numeric_limits<float>::max();
            int bestIndex = -1;

            for (size_t j = 0; j < points.size(); ++j)
            {
                if (used[j])
                    continue;

                float d = last.DistanceSq(points[j]);
                if (d < bestDist)
                {
                    bestDist = d;
                    bestIndex = static_cast<int>(j);
                }
            }

            used[bestIndex] = true;
            orderedPoints.push_back(points[bestIndex]);
        }
        points = orderedPoints;
    }
    void CleanupPath()
    {
        RemoveDuplicates(roadPath, roadPathWidth, 0.1f);
        OrderLoopPath(roadPath, roadPathWidth);
    }
    void CleanupCheckpoints()
    {
        RemoveDuplicates(checkpointsPositions, 5.0f);
        OrderLoopPath(checkpointsPositions);
    }
    std::array<char, 36> keys = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H',
                                 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z'};
    int GetKeyIndex(char c)
    {
        auto it = std::find(keys.begin(), keys.end(), c);
        if (it != keys.end())
            return std::distance(keys.begin(), it);
        return -1;
    }
    std::vector<std::string> GetFilesRecursive(const std::string &directory, const std::vector<std::string> &extensions)
    {
        std::vector<std::string> files;
        std::cout << directory << std::endl;
        std::cout << "Current working directory: " << std::filesystem::current_path() << std::endl;

        for (const auto &entry : fs::recursive_directory_iterator(directory))
        {
            if (!entry.is_regular_file())
                continue;

            std::string ext = entry.path().extension().string();

            for (const auto &e : extensions)
            {
                if (ext == e)
                {
                    files.push_back(entry.path().string());
                    break;
                }
            }
        }
        return files;
    }
    std::string GetTopDirectoryName(const std::string &pathStr)
    {
        std::filesystem::path p(pathStr);
        return p.filename().string();
    }
    std::string GetNameWithoutExtension(const std::string &filepath)
    {
        // Get filename
        size_t slash = filepath.find_last_of("/\\");
        std::string filename = (slash == std::string::npos) ? filepath : filepath.substr(slash + 1);

        // Remove extension
        size_t dot = filename.find_last_of('.');
        if (dot == std::string::npos)
            return filename;

        return filename.substr(0, dot);
    }
    GridTile &GetTile(int x, int y)
    {
        int index = y * size.getX() + x;
        return gridTiles[index];
    }
    GridTile *GetRandomStartTile()
    {
        GridTile *bestTile = nullptr;

        for (auto &tile : gridTiles)
        {
            if (!tile.active || tile.isIntersection)
                continue;

            int x = tile.position.getX();
            int y = tile.position.getY();

            GridTile *left = &GetTile(x - 1, y);
            GridTile *right = &GetTile(x + 1, y);
            GridTile *up = &GetTile(x, y + 1);
            GridTile *down = &GetTile(x, y - 1);

            bool hasLeft = left && left->active;
            bool hasRight = right && right->active;
            bool hasUp = up && up->active;
            bool hasDown = down && down->active;

            // Only LEFT-RIGHT straight tiles
            bool horizontal = hasLeft && hasRight && !hasUp && !hasDown;

            if (!horizontal)
                continue;

            if (!bestTile)
            {
                bestTile = &tile;
                continue;
            }

            // Pick the tile with the smallest (x, y)
            int bx = bestTile->position.getX();
            int by = bestTile->position.getY();

            if (x < bx || (x == bx && y < by))
            {
                bestTile = &tile;
            }
        }

        if (bestTile)
            bestTile->isStart = true;

        return bestTile;
    }
    void SetRandomTilesAsIntersection(int count)
    {
        std::vector<GridTile *> candidates;

        // Collect ONLY straight tiles
        for (auto &tile : gridTiles)
        {
            if (!tile.active || tile.isIntersection || tile.isStart)
                continue;

            int x = tile.position.getX();
            int y = tile.position.getY();

            GridTile *left = &GetTile(x - 1, y);
            GridTile *right = &GetTile(x + 1, y);
            GridTile *up = &GetTile(x, y + 1);
            GridTile *down = &GetTile(x, y - 1);

            bool hasLeft = left && left->active;
            bool hasRight = right && right->active;
            bool hasUp = up && up->active;
            bool hasDown = down && down->active;

            int connections = hasLeft + hasRight + hasUp + hasDown;

            bool horizontal = hasLeft && hasRight;
            bool vertical = hasUp && hasDown;

            // STRICT straight tile
            if (connections == 2 && (horizontal || vertical))
            {
                candidates.push_back(&tile);
            }
        }

        if (candidates.empty())
            return;

        // Clamp
        if (count > static_cast<int>(candidates.size()))
            count = candidates.size();

        // Shuffle usando el RNG interno
        std::shuffle(candidates.begin(), candidates.end(), rng);

        // Promote to intersection
        for (int i = 0; i < count; ++i)
        {
            candidates[i]->isIntersection = true;
        }
    }
    float NormalizeAngle(float angle)
    {
        angle = std::fmod(angle, 360.0f);
        if (angle < -360.0f)
            angle += 360.0f;
        if (angle > 360.0f)
            angle -= 360.0f;
        return angle;
    }
};