#include "ObjectsManager.h"
#include "../../cmp/item.hpp"
#include "../../cmp/physic.hpp"
#include "../../cmp/colision.hpp"
#include "../../data/items.hpp"

#define RAD2DEG (180.f / 3.14159f)
ObjectsManager::ObjectsManager(std::vector<Vector3D> &path, std::vector<float> &pathWidth, uint32_t seed)
{
    this->path = path;
    this->pathWidth = pathWidth;
    this->pathLength = 0;
    for (int i = 0; i < path.size() - 1; i++)
    {
        this->pathLength += path.at(i).Distance(path.at(i + 1));
    }
    
    // Inicializar RNG interno
    if (seed == 0) {
        // Singleplayer: usar dispositivo aleatorio
        rng = std::mt19937(std::random_device{}());
    } else {
        // Multiplayer: usar seed determinista
        rng = std::mt19937(seed);
    }
}
void ObjectsManager::Instantiate(EntityManager &entityManager, ModelLib &modelLib)
{
    // Instantiate_Path(entityManager, modelLib, modelLib.Get("ramp30"), 30, 5);
    /*Instantiate_Path(entityManager, modelLib, modelLib.Get("light_1"), 40, -11, 0);
    Instantiate_Path(entityManager, modelLib, modelLib.Get("light_1"), 40, 11, 0, true);
    // Right curve signs
    Instantiate_Path(entityManager, modelLib, modelLib.Get("Curve_Sign_Right"), 15, 8, 0, true, 15, 105, 115);
    Instantiate_Path(entityManager, modelLib, modelLib.Get("Curve_Sign_Right_2"), 15, 8, 0, true, 15, 115, 250);
    // Left curve signs
    Instantiate_Path(entityManager, modelLib, modelLib.Get("Curve_Sign_Left"), 15, -8, 0, true, -15, 105, 115);
    Instantiate_Path(entityManager, modelLib, modelLib.Get("Curve_Sign_Left_2"), 15, -8, 0, true, -15, 115, 250);
    // Checkpoints
    Instantiate_Path(entityManager, modelLib, modelLib.GetRandom({"Checkpoint_1", "Checkpoint_2"}), 500, -8, 0, true, 180);
    Instantiate_Path(entityManager, modelLib, modelLib.GetRandom({"Checkpoint_1", "Checkpoint_2"}), 500, 8, 0, true, 0);
    checkpointCenters = CalculatePathAnchors(500, 0);
    // Other objects
    Instantiate_Path(entityManager, modelLib, modelLib.Get("butacas"), 300, -15);
    Instantiate_Trees(entityManager, modelLib);*/
    //Instantiate_LootBoxes(entityManager, modelLib, 300, 750, 0, 2, 4, false);
}

void ObjectsManager::Instantiate_Path(EntityManager &entityManager, ModelLib &modelLib, ModelData *instance, float separation,
                                      float lateralOffset, float startOffset, bool invert, float offsetAngle,
                                      float filter_curveMinPercentage, float filter_curveMaxPercentage)
{
    float dist = startOffset;
    float totalDist = 0;
    if (separation <= 0)
    {
        return;
    }
    float maxDist = separation;
    float cDist = 0;  // current distance
    float tsDist = 0; // total section distance
    float diff = 0;
    int inst = 0;
    float cPercentage = 0;
    Vector3D lastPerpPoint{};
    // path.push_back(path.at(0));
    for (int i = 0; i < path.size() - 1; i++)
    {
        Vector3D &point = path.at(i);
        Vector3D &nextPoint = path.at(i + 1);
        tsDist = point.Distance(nextPoint);
        // std::cout << inst << " : " << tsDist << std::endl;
        cDist = 0;
        float maxStep = std::min(tsDist, separation);
        while (cDist < tsDist)
        {
            if (totalDist >= startOffset && dist >= separation)
            {
                cDist -= dist - separation;
                diff = tsDist - cDist;
                float t = diff / std::max(0.01f, tsDist);
                t = 1 - t;
                Vector3D lerpPoint = point.Lerp(nextPoint, t);
                Vector3D pathDir = (nextPoint - point);
                float Y_rotation = std::atan2(pathDir.getRefX(), pathDir.getRefZ()) * RAD2DEG;
                Vector3D perpDir = nextPoint.PerpendicularY(point);
                Vector3D perpPoint = lerpPoint + perpDir * lateralOffset;
                cPercentage = perpPoint.Distance(lastPerpPoint) / separation * 100.f;
                lastPerpPoint = perpPoint;
                dist = 0;
                if (filter_curveMinPercentage != 0)
                {
                    if (filter_curveMinPercentage > cPercentage)
                    {
                        goto dontSpawn;
                    }
                }
                if (filter_curveMaxPercentage != 0)
                {
                    if (filter_curveMaxPercentage < cPercentage)
                    {
                        goto dontSpawn;
                    }
                }
                Entity *object = entityManager.AddEntity();
                CMP::render render_cmp = CMP::render();
                render_cmp.model = &instance->model;
                render_cmp.position = {perpPoint.getRefX(), perpPoint.getRefY(), perpPoint.getRefZ()};
                render_cmp.axis_of_rotation = {0, 1, 0};
                render_cmp.rotation = (invert ? Y_rotation + 180 : Y_rotation) + offsetAngle;
                render_cmp.color = 0xFFFFFFFF;
                entityManager.render_comp.Add(object, render_cmp);
                // inst++;
                //  std::cout << inst << " : " << dist << " : " << perpPoint << std::endl;
            }
        dontSpawn:
            if (cDist + maxStep > tsDist)
            {
                dist += tsDist - cDist;
                break;
            }
            cDist += maxStep;
            dist += maxStep;
            totalDist += maxStep;
        }
    }
}
void ObjectsManager::Instantiate_Trees(EntityManager &entityManager, ModelLib &modelLib) {}

void ObjectsManager::Instantiate_LootBoxes(EntityManager &entityManager, ModelLib &modelLib, float minDistance, float maxDistance,
                                           float spacing, int minCubesPerRow, int maxCubesPerRow, bool invert)
{
    float current_distance = 0;
    ModelData *lootcubeModel = modelLib.Get("ItemBox");

    bool spacingMode = (spacing == 0);

    while (current_distance < pathLength)
    {
        current_distance += Random(minDistance, maxDistance);

        Vector3D point = GetPointByDistance(current_distance);
        if (point.getRefX() == 0 && point.getRefZ() == 0)
            continue;

        int pointIndex = GetPathPointByDistance(current_distance);
        if (pointIndex < 0 || pointIndex >= (int) pathWidth.size())
            continue;

        float sectionWidth = pathWidth.at(pointIndex);

        Vector3D lastPoint = path.at(pointIndex);

        Vector3D pathDir = (point - lastPoint);

        float Y_rotation = std::atan2(pathDir.getRefX(), pathDir.getRefZ()) * RAD2DEG;

        Vector3D perpDir = point.PerpendicularY(lastPoint);

        int rowCount = std::max(1, Random(minCubesPerRow, maxCubesPerRow));

        float localSpacing = spacing;
        float midPoint;

        if (spacingMode)
        {
            localSpacing = sectionWidth / rowCount;
            midPoint = -(sectionWidth / 2.f) + (localSpacing / 2.f);
        }
        else
        {
            midPoint = -(localSpacing * (rowCount - 1) * 0.5f);
        }

        for (int i = 0; i < rowCount; i++)
        {
            Vector3D perpPoint = point + perpDir * (midPoint + (localSpacing * i));

            perpPoint.setY(point.getRefY() + 1.0f);

            Entity *object = entityManager.AddEntity();

            // =====================
            // RENDER
            // =====================
            CMP::render render_cmp{};
            render_cmp.model = &lootcubeModel->model;
            render_cmp.position = {perpPoint.getRefX(), perpPoint.getRefY(), perpPoint.getRefZ()};
            render_cmp.axis_of_rotation = {0, 1, 0};
            render_cmp.rotation = (invert ? Y_rotation + 180 : Y_rotation);
            render_cmp.color = 0xFFFFFFFF;

            entityManager.render_comp.Add(object, render_cmp);

            // =====================
            // ANIMATION (spin)
            // =====================
            CMP::animation animation_cmp{};
            animation_cmp.rotationDelta = Vector3D(0, 1, 0);
            entityManager.animation_comp.Add(object, animation_cmp);

            // =====================
            // PHYSICS
            // =====================
            CMP::physic physic_cmp{
                .position = {perpPoint.getRefX(), perpPoint.getRefY(), perpPoint.getRefZ()},
                .axis_of_rotation = {0.0f, 1.0f, 0.0f},
                .speed = {0.0f, 0.0f, 0.0f},
                .acceleration = {0.0f, 0.0f, 0.0f},
                .force = {0.0f, 0.0f, 0.0f},
                .rotation = 0.0f,
                .friction = 0.0f,
                .mass = 0.1f,
                .maxSpeed = 0.0f};
            entityManager.physics_comp.Add(object, physic_cmp);

            // =====================
            // COLLISION
            // =====================
            CMP::colision collision_cmp{
                .collisionRadiusX = 1.0f, .collisionRadiusY = 1.0f, .collisionRadiusZ = 1.0f, .canCollide = false};

            entityManager.collision_comp.Add(object, collision_cmp);

            // =====================
            // ITEM PICKUP
            // =====================
            auto randomItem = DATA::ItemLibrary::get_random_item();

            CMP::ItemPickupComponent item_pickup_cmp{
                .item_id = randomItem.id, .can_be_picked_up = true, .pickup_radius = 1.5f, .is_permanent = false};

            entityManager.item_pickUp_comp.Add(object, item_pickup_cmp);
        }
    }
}

Vector3D ObjectsManager::GetPointByDistance(float distance)
{
    float current_distance = 0;
    for (int i = 0; i < path.size() - 1; i++)
    {
        current_distance += path.at(i).Distance(path.at(i + 1));
        if (current_distance >= distance)
        {
            float betweenPointsDistance = path.at(i).Distance(path.at(i + 1));
            float remainingDistance = current_distance - distance;
            float t = remainingDistance / betweenPointsDistance;
            return path.at(i).Lerp(path.at(i + 1), t);
        }
    }
    return Vector3D(0, 0, 0);
}
int ObjectsManager::GetPathPointByDistance(float distance)
{
    float current_distance = 0;
    for (int i = 0; i < path.size() - 1; i++)
    {
        current_distance += path.at(i).Distance(path.at(i + 1));
        if (current_distance >= distance)
        {
            return i;
        }
    }
    return -1;
}

std::vector<Vector3D> ObjectsManager::CalculatePathAnchors(float separation, float startOffset, float filter_curveMinPercentage,
                                                           float filter_curveMaxPercentage)
{
    std::vector<Vector3D> anchors;
    float dist = startOffset;
    float totalDist = 0;
    if (separation <= 0)
    {
        return anchors;
    }

    float cDist = 0;
    float tsDist = 0;
    float diff = 0;
    float cPercentage = 0;
    Vector3D lastAnchorPoint{};

    for (int i = 0; i < path.size() - 1; i++)
    {
        Vector3D &point = path.at(i);
        Vector3D &nextPoint = path.at(i + 1);
        tsDist = point.Distance(nextPoint);
        cDist = 0;
        float maxStep = std::min(tsDist, separation);
        while (cDist < tsDist)
        {
            if (totalDist >= startOffset && dist >= separation)
            {
                cDist -= dist - separation;
                diff = tsDist - cDist;
                float t = diff / std::max(0.01f, tsDist);
                t = 1 - t;
                Vector3D lerpPoint = point.Lerp(nextPoint, t);
                cPercentage = lerpPoint.Distance(lastAnchorPoint) / separation * 100.f;
                lastAnchorPoint = lerpPoint;
                dist = 0;

                if (filter_curveMinPercentage != 0 && filter_curveMinPercentage > cPercentage)
                {
                    goto dontCollect;
                }
                if (filter_curveMaxPercentage != 0 && filter_curveMaxPercentage < cPercentage)
                {
                    goto dontCollect;
                }

                anchors.push_back(lerpPoint);
            }
        dontCollect:
            if (cDist + maxStep > tsDist)
            {
                dist += tsDist - cDist;
                break;
            }
            cDist += maxStep;
            dist += maxStep;
            totalDist += maxStep;
        }
    }

    return anchors;
}