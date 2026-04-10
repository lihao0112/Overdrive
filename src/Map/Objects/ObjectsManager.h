#pragma once
#include "../../ECS/EntityManager.hpp"
#include "../../Models/ModelInstance.h"
#include "../../Models/ModelLib.h"

#include "../../Types/Vector3D.hpp"
#include "../../ECS/Entity.hpp"
#include <random>
#include <vector>

struct ObjectsManager
{
    std::vector<Vector3D> path;
    std::vector<float> pathWidth;
    std::vector<Vector3D> checkpointCenters;
    float pathLength = 0;
    std::mt19937 rng; // RNG interno para generación determinista
    
    ObjectsManager(std::vector<Vector3D> &path, std::vector<float> &pathWidth, uint32_t seed = 0);
    void Instantiate(EntityManager &entityManager, ModelLib &modelLib);
    void Instantiate_Path(EntityManager &entityManager, ModelLib &modelLib, ModelData *instance,
                          float separation = 1.f, float lateralOffset = 5.f, float startOffset = 0.f, bool invert = false,
                          float offsetAngle = 0.f, float filter_curveMinPercentage = 0, float filter_curveMaxPercentage = 0);
    void Instantiate_Trees(EntityManager &entityManager, ModelLib &modelLib);
    void Instantiate_LootBoxes(EntityManager &entityManager, ModelLib &modelLib, float minDistance,
                               float maxDistance, float spacing, int minCubesPerRow, int maxCubesPerRow, bool invert);
    float Random(float min, float max)
    {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(rng);
    }
    int Random(int min, int max)
    {
        std::uniform_int_distribution<int> dist(min, max);
        return dist(rng);
    }
    Vector3D GetPointByDistance(float distance);
    int GetPathPointByDistance(float distance);
    std::vector<Vector3D> CalculatePathAnchors(float separation, float startOffset = 0.f,
                                               float filter_curveMinPercentage = 0.f,
                                               float filter_curveMaxPercentage = 0.f);
};
