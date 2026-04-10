#include "MapManager.h"
#include "../../FilesSystem/FilesManager.hpp"
#include "../../fachada/estructures/models/miRender.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <cctype>
#include <string>
#include <vector>
#include <random>

namespace
{
    std::string ToLowerCopy(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return value;
    }

    bool Contains(const std::string &value, const std::string &needle)
    {
        return value.find(needle) != std::string::npos;
    }

    bool IsExcludedNonWallName(const std::string &lowerName)
    {
        return Contains(lowerName, "light") || Contains(lowerName, "checkpoint") || Contains(lowerName, "finish") ||
               Contains(lowerName, "meta") || Contains(lowerName, "road") || Contains(lowerName, "tile_") ||
               Contains(lowerName, "marking") || Contains(lowerName, "sign") || Contains(lowerName, "spectator") ||
               Contains(lowerName, "plane") || Contains(lowerName, "traffic");
    }

    bool IsWallLikeModelName(const std::string &modelName)
    {
        const std::string lowerName = ToLowerCopy(modelName);
        if (IsExcludedNonWallName(lowerName))
        {
            return false;
        }
        return Contains(lowerName, "barrier") || Contains(lowerName, "fence") || Contains(lowerName, "guardrail") ||
               Contains(lowerName, "wall");
    }

    bool IsStartOpenCenterModelName(const std::string &modelName)
    {
        return modelName == "RoadStraight.004" || modelName == "RoadStraight.005" || modelName == "RoadStraight.008";
    }

    bool IsStraightRdBarrierModelName(const std::string &modelName)
    {
        return Contains(modelName, "StraightBarrier") && !Contains(modelName, "StraightBarrier.003");
    }

    bool IsStraightHwBarrierModelName(const std::string &modelName)
    {
        return Contains(modelName, "StraightBarrier.003");
    }

    bool IsRoundaboutBarrierModelName(const std::string &modelName)
    {
        return Contains(modelName, "StraightBarrier.001");
    }

    bool IsTemporaryDirectionalBarrierModelName(const std::string &modelName)
    {
        return Contains(modelName, "TemporaryDirectionalBarrier");
    }

    void AddTemporaryBarrierRoundaboutColliderChain(EntityManager &entityManager, const CMP::render &renderCmp,
                                                    const CMP::colision &baseCollision)
    {
        const bool longAxisIsX = baseCollision.collisionRadiusX >= baseCollision.collisionRadiusZ;
        const float longHalf = longAxisIsX ? baseCollision.collisionRadiusX : baseCollision.collisionRadiusZ;
        const float shortHalf = longAxisIsX ? baseCollision.collisionRadiusZ : baseCollision.collisionRadiusX;

        // Tres piezas más cortas: extremo, unión central, extremo.
        // El collider central solapa a los laterales para evitar huecos.
        const float thinHalf = std::clamp(shortHalf * 0.12f, 0.07f, 0.75f);
        const float endHalfLong = std::clamp(longHalf * 0.13f, 0.30f, 1.70f);
        const float bridgeHalfLong = std::clamp(longHalf * 0.19f, 0.40f, 2.30f);
        const float endStep = endHalfLong * 1.45f;

        CMP::physic physicCmp{};
        physicCmp.position = renderCmp.position;
        physicCmp.axis_of_rotation = {0.f, 1.f, 0.f};
        physicCmp.speed = {0.f, 0.f, 0.f};
        physicCmp.acceleration = {0.f, 0.f, 0.f};
        physicCmp.force = {0.f, 0.f, 0.f};
        physicCmp.rotation = renderCmp.rotation;
        physicCmp.friction = 0.f;
        physicCmp.mass = 1000000.f;
        physicCmp.maxSpeed = 0.f;
        physicCmp.moveForce = 0.f;

        for (int i = -1; i <= 1; ++i)
        {
            CMP::colision col = baseCollision;
            if (longAxisIsX)
            {
                col.collisionRadiusX = (i == 0) ? bridgeHalfLong : endHalfLong;
                col.collisionRadiusZ = thinHalf;
                col.colliderOffset.x_ = baseCollision.colliderOffset.x_ + endStep * static_cast<float>(i);
            }
            else
            {
                col.collisionRadiusX = thinHalf;
                col.collisionRadiusZ = (i == 0) ? bridgeHalfLong : endHalfLong;
                col.colliderOffset.z_ = baseCollision.colliderOffset.z_ + endStep * static_cast<float>(i);
            }

            Entity *piece = entityManager.AddEntity();
            entityManager.physics_comp.Add(piece, physicCmp);
            entityManager.collision_comp.Add(piece, col);
        }

        // Dos colisiones de enlace exteriores mas cercanas al bloque principal,
        // con mas solape para conectar mejor con la barrera vecina.
        const float linkHalfLong = std::max(endHalfLong * 1.60f, 0.70f);
        const float linkCenterOffset = endStep + (endHalfLong * 0.55f);
        for (int i = -1; i <= 1; i += 2)
        {
            CMP::colision link = baseCollision;
            if (longAxisIsX)
            {
                link.collisionRadiusX = linkHalfLong;
                link.collisionRadiusZ = thinHalf;
                link.colliderOffset.x_ = baseCollision.colliderOffset.x_ + linkCenterOffset * static_cast<float>(i);
            }
            else
            {
                link.collisionRadiusX = thinHalf;
                link.collisionRadiusZ = linkHalfLong;
                link.colliderOffset.z_ = baseCollision.colliderOffset.z_ + linkCenterOffset * static_cast<float>(i);
            }

            Entity *linkEntity = entityManager.AddEntity();
            entityManager.physics_comp.Add(linkEntity, physicCmp);
            entityManager.collision_comp.Add(linkEntity, link);
        }

        // Collider extra de enlace para unir las piezas y cerrar micro-huecos.
        CMP::colision connector = baseCollision;
        if (longAxisIsX)
        {
            connector.collisionRadiusX = std::max(0.25f, bridgeHalfLong * 0.75f);
            connector.collisionRadiusZ = std::max(0.10f, thinHalf * 1.90f);
            connector.colliderOffset.x_ = baseCollision.colliderOffset.x_;
            connector.colliderOffset.z_ = baseCollision.colliderOffset.z_;
        }
        else
        {
            connector.collisionRadiusX = std::max(0.10f, thinHalf * 1.90f);
            connector.collisionRadiusZ = std::max(0.25f, bridgeHalfLong * 0.75f);
            connector.colliderOffset.x_ = baseCollision.colliderOffset.x_;
            connector.colliderOffset.z_ = baseCollision.colliderOffset.z_;
        }

        Entity *connectorEntity = entityManager.AddEntity();
        entityManager.physics_comp.Add(connectorEntity, physicCmp);
        entityManager.collision_comp.Add(connectorEntity, connector);
    }

    bool BuildExactCollisionFromModel(const NM::Modelo *model, const std::string &modelName, const Vector3D &scale,
                                      CMP::colision &outCollision)
    {
        if (model == nullptr)
        {
            return false;
        }

        // Exact bounds when using miModelo backend.
        if (const auto *miModel = dynamic_cast<const NM::miModelo *>(model))
        {
            bool hasVertex = false;
            Vector3D minCorner{};
            Vector3D maxCorner{};

            const auto &meshes = miModel->getMeshes();
            for (const auto &mesh : meshes)
            {
                if (!mesh)
                {
                    continue;
                }

                for (const auto &v : mesh->getVertices())
                {
                    const Vector3D &p = v.position_;
                    if (!hasVertex)
                    {
                        minCorner = p;
                        maxCorner = p;
                        hasVertex = true;
                    }
                    else
                    {
                        minCorner.x_ = std::min(minCorner.x_, p.x_);
                        minCorner.y_ = std::min(minCorner.y_, p.y_);
                        minCorner.z_ = std::min(minCorner.z_, p.z_);
                        maxCorner.x_ = std::max(maxCorner.x_, p.x_);
                        maxCorner.y_ = std::max(maxCorner.y_, p.y_);
                        maxCorner.z_ = std::max(maxCorner.z_, p.z_);
                    }
                }
            }

            if (hasVertex)
            {
                const Vector3D center{(minCorner.x_ + maxCorner.x_) * 0.5f, (minCorner.y_ + maxCorner.y_) * 0.5f,
                                      (minCorner.z_ + maxCorner.z_) * 0.5f};
                const Vector3D size{std::fabs(maxCorner.x_ - minCorner.x_), std::fabs(maxCorner.y_ - minCorner.y_),
                                    std::fabs(maxCorner.z_ - minCorner.z_)};

                outCollision.collisionRadiusX = std::max(0.1f, size.x_ * 0.5f * std::fabs(scale.x_));
                outCollision.collisionRadiusY = std::max(0.1f, size.y_ * 0.5f * std::fabs(scale.y_));
                outCollision.collisionRadiusZ = std::max(0.1f, size.z_ * 0.5f * std::fabs(scale.z_));
                outCollision.colliderOffset = {center.x_ * scale.x_, center.y_ * scale.y_, center.z_ * scale.z_};
                outCollision.canCollide = true;
                outCollision.isStatic = true;

                return true;
            }
        }

        // Fallback sin mesh bounds: aproximacion por nombre para mantener colisiones utiles.
        const float sx = std::max(0.1f, std::fabs(scale.x_));
        const float sy = std::max(0.1f, std::fabs(scale.y_));
        const float sz = std::max(0.1f, std::fabs(scale.z_));

        const std::string lowerName = ToLowerCopy(modelName);

        float halfX = std::max(0.9f, sx);
        float halfY = std::max(1.0f, sy);
        float halfZ = std::max(0.9f, sz);

        if (Contains(lowerName, "straightbarrier.001"))
        {
            halfX = 2.2f * sx;
            halfZ = 11.0f * sz;
        }
        else if (Contains(lowerName, "straightbarrier.003"))
        {
            halfX = 1.8f * sx;
            halfZ = 9.5f * sz;
        }
        else if (Contains(lowerName, "straightbarrier"))
        {
            halfX = 1.8f * sx;
            halfZ = 8.5f * sz;
        }
        else if (modelName == "RoadStraight.004" || modelName == "RoadStraight.005" || modelName == "RoadStraight.008")
        {
            // Piezas de salida/meta: ancho mayor para que el centro abierto quede realmente en la calzada.
            halfX = 8.8f * sx;
            halfZ = 7.0f * sz;
        }
        else if (Contains(lowerName, "barrier") || Contains(lowerName, "guardrail") || Contains(lowerName, "fence") ||
                 Contains(lowerName, "wall"))
        {
            halfX = 1.4f * sx;
            halfZ = 7.0f * sz;
        }

        outCollision.collisionRadiusX = halfX;
        outCollision.collisionRadiusY = halfY;
        outCollision.collisionRadiusZ = halfZ;
        outCollision.colliderOffset = {0.f, 0.f, 0.f};
        outCollision.canCollide = true;
        outCollision.isStatic = true;
        return true;
    }

    void AddExactWallModelColliderIfNeeded(EntityManager &entityManager, Entity *entity, const CMP::render &renderCmp,
                                           const std::string &modelName, bool allowWideExact, bool forceOpenCenter,
                                           bool openCenterByThirds, bool forceFullExact)
    {
        if (entity == nullptr || renderCmp.model == nullptr)
        {
            return;
        }

        if (!forceOpenCenter && !forceFullExact && !IsWallLikeModelName(modelName))
        {
            return;
        }

        CMP::colision collisionCmp{};
        if (!BuildExactCollisionFromModel(renderCmp.model, modelName, renderCmp.scale, collisionCmp))
        {
            return;
        }

        CMP::physic physicCmp{};
        physicCmp.position = renderCmp.position;
        physicCmp.axis_of_rotation = {0.f, 1.f, 0.f};
        physicCmp.speed = {0.f, 0.f, 0.f};
        physicCmp.acceleration = {0.f, 0.f, 0.f};
        physicCmp.force = {0.f, 0.f, 0.f};
        physicCmp.rotation = renderCmp.rotation;
        physicCmp.friction = 0.f;
        physicCmp.mass = 1000000.f;
        physicCmp.maxSpeed = 0.f;
        physicCmp.moveForce = 0.f;

        if (forceOpenCenter)
        {
            if (openCenterByThirds)
            {
                // TemporaryDirectionalBarrier y StraightBarrier.001: apertura radical en forma de cruz
                // Otros modelos: reparto en 3 estándar
                const bool isRoundaboutBarrier = Contains(ToLowerCopy(modelName), "straightbarrier.001");
                const bool isTemporaryBarrier = IsTemporaryDirectionalBarrierModelName(modelName);
                const bool aggressiveOpening = isRoundaboutBarrier || isTemporaryBarrier;

                if (isTemporaryBarrier)
                {
                    AddTemporaryBarrierRoundaboutColliderChain(entityManager, renderCmp, collisionCmp);
                    return;
                }
                
                if (aggressiveOpening && isRoundaboutBarrier)
                {
                    // Para StraightBarrier.001: crear 4 piezas (cruz: left-front, left-rear, right-front, right-rear)
                    // Cada pieza es 10% en X (lateral) y 1/3 en Z (longitud)
                    const float halfX = collisionCmp.collisionRadiusX;
                    const float halfZ = collisionCmp.collisionRadiusZ;
                    
                    const float keepHalfX = std::max(0.1f, halfX * 0.10f);
                    const float keepHalfZ = std::max(0.1f, halfZ / 3.0f);
                    
                    const float sideOffsetX = halfX;  // Mover a extremos en X
                    const float frontOffsetZ = halfZ * (2.0f / 3.0f);  // Posición frontal
                    const float rearOffsetZ = halfZ * (2.0f / 3.0f);   // Posición trasera (igual magnitud, opuesto)
                    
                    // Left-Front
                    CMP::colision lf = collisionCmp;
                    lf.collisionRadiusX = keepHalfX;
                    lf.collisionRadiusZ = keepHalfZ;
                    lf.colliderOffset.x_ = collisionCmp.colliderOffset.x_ - sideOffsetX;
                    lf.colliderOffset.z_ = collisionCmp.colliderOffset.z_ - frontOffsetZ;
                    
                    // Left-Rear
                    CMP::colision lr = collisionCmp;
                    lr.collisionRadiusX = keepHalfX;
                    lr.collisionRadiusZ = keepHalfZ;
                    lr.colliderOffset.x_ = collisionCmp.colliderOffset.x_ - sideOffsetX;
                    lr.colliderOffset.z_ = collisionCmp.colliderOffset.z_ + rearOffsetZ;
                    
                    // Right-Front
                    CMP::colision rf = collisionCmp;
                    rf.collisionRadiusX = keepHalfX;
                    rf.collisionRadiusZ = keepHalfZ;
                    rf.colliderOffset.x_ = collisionCmp.colliderOffset.x_ + sideOffsetX;
                    rf.colliderOffset.z_ = collisionCmp.colliderOffset.z_ - frontOffsetZ;
                    
                    // Right-Rear
                    CMP::colision rr = collisionCmp;
                    rr.collisionRadiusX = keepHalfX;
                    rr.collisionRadiusZ = keepHalfZ;
                    rr.colliderOffset.x_ = collisionCmp.colliderOffset.x_ + sideOffsetX;
                    rr.colliderOffset.z_ = collisionCmp.colliderOffset.z_ + rearOffsetZ;
                    
                    Entity *lfEntity = entityManager.AddEntity();
                    Entity *lrEntity = entityManager.AddEntity();
                    Entity *rfEntity = entityManager.AddEntity();
                    Entity *rrEntity = entityManager.AddEntity();
                    
                    entityManager.physics_comp.Add(lfEntity, physicCmp);
                    entityManager.collision_comp.Add(lfEntity, lf);
                    entityManager.physics_comp.Add(lrEntity, physicCmp);
                    entityManager.collision_comp.Add(lrEntity, lr);
                    entityManager.physics_comp.Add(rfEntity, physicCmp);
                    entityManager.collision_comp.Add(rfEntity, rf);
                    entityManager.physics_comp.Add(rrEntity, physicCmp);
                    entityManager.collision_comp.Add(rrEntity, rr);
                    
                    return;
                }
                
                // Para otros modelos con agresiveOpening o casos estándar
                const bool splitAlongX = isRoundaboutBarrier ? true : (collisionCmp.collisionRadiusX <= collisionCmp.collisionRadiusZ);
                CMP::colision sideA = collisionCmp;
                CMP::colision sideB = collisionCmp;

                if (splitAlongX)
                {
                    const float halfX = collisionCmp.collisionRadiusX;
                    float keepHalfX;
                    float sideOffsetX;
                    
                    if (aggressiveOpening)
                    {
                        // Apertura muy agresiva: solo 10% de grosor en bordes
                        keepHalfX = std::max(0.1f, halfX * 0.10f);
                        sideOffsetX = halfX * 0.80f;
                    }
                    else
                    {
                        // Apertura estándar en tercios
                        keepHalfX = std::max(0.1f, halfX / 3.0f);
                        sideOffsetX = halfX * (2.0f / 3.0f);
                    }
                    
                    sideA.collisionRadiusX = keepHalfX;
                    sideB.collisionRadiusX = keepHalfX;
                    sideA.colliderOffset.x_ = collisionCmp.colliderOffset.x_ - sideOffsetX;
                    sideB.colliderOffset.x_ = collisionCmp.colliderOffset.x_ + sideOffsetX;
                }
                else
                {
                    const float halfZ = collisionCmp.collisionRadiusZ;
                    float keepHalfZ;
                    float sideOffsetZ;
                    
                    if (aggressiveOpening)
                    {
                        // Apertura muy agresiva: solo 10% de grosor en bordes
                        keepHalfZ = std::max(0.1f, halfZ * 0.10f);
                        sideOffsetZ = halfZ * 0.80f;
                    }
                    else
                    {
                        // Apertura estándar en tercios
                        keepHalfZ = std::max(0.1f, halfZ / 3.0f);
                        sideOffsetZ = halfZ * (2.0f / 3.0f);
                    }
                    
                    sideA.collisionRadiusZ = keepHalfZ;
                    sideB.collisionRadiusZ = keepHalfZ;
                    sideA.colliderOffset.z_ = collisionCmp.colliderOffset.z_ - sideOffsetZ;
                    sideB.colliderOffset.z_ = collisionCmp.colliderOffset.z_ + sideOffsetZ;
                }

                Entity *sideEntityA = entityManager.AddEntity();
                Entity *sideEntityB = entityManager.AddEntity();
                entityManager.physics_comp.Add(sideEntityA, physicCmp);
                entityManager.collision_comp.Add(sideEntityA, sideA);
                entityManager.physics_comp.Add(sideEntityB, physicCmp);
                entityManager.collision_comp.Add(sideEntityB, sideB);
                return;
            }

            // Modo normal: abrir centro por el eje mas estrecho.
            const bool splitAlongX = collisionCmp.collisionRadiusX <= collisionCmp.collisionRadiusZ;
            CMP::colision sideA = collisionCmp;
            CMP::colision sideB = collisionCmp;

            if (splitAlongX)
            {
                const float stripHalfX = std::clamp(collisionCmp.collisionRadiusX * 0.18f, 0.25f, 1.2f);
                const float edgeOffset = std::max(0.0f, collisionCmp.collisionRadiusX - stripHalfX - 0.08f);
                sideA.collisionRadiusX = stripHalfX;
                sideB.collisionRadiusX = stripHalfX;
                sideA.colliderOffset.x_ = collisionCmp.colliderOffset.x_ - edgeOffset;
                sideB.colliderOffset.x_ = collisionCmp.colliderOffset.x_ + edgeOffset;
            }
            else
            {
                const float stripHalfZ = std::clamp(collisionCmp.collisionRadiusZ * 0.18f, 0.25f, 1.2f);
                const float edgeOffset = std::max(0.0f, collisionCmp.collisionRadiusZ - stripHalfZ - 0.08f);
                sideA.collisionRadiusZ = stripHalfZ;
                sideB.collisionRadiusZ = stripHalfZ;
                sideA.colliderOffset.z_ = collisionCmp.colliderOffset.z_ - edgeOffset;
                sideB.colliderOffset.z_ = collisionCmp.colliderOffset.z_ + edgeOffset;
            }

            Entity *sideEntityA = entityManager.AddEntity();
            Entity *sideEntityB = entityManager.AddEntity();
            entityManager.physics_comp.Add(sideEntityA, physicCmp);
            entityManager.collision_comp.Add(sideEntityA, sideA);
            entityManager.physics_comp.Add(sideEntityB, physicCmp);
            entityManager.collision_comp.Add(sideEntityB, sideB);
            return;
        }

        if (forceFullExact)
        {
            entityManager.physics_comp.Add(entity, physicCmp);
            entityManager.collision_comp.Add(entity, collisionCmp);
            return;
        }

        if (allowWideExact)
        {
            // Evita usar bbox completo de modelos grandes en glorietas para no bloquear el centro.
            const float fullX = collisionCmp.collisionRadiusX * 2.0f;
            const float fullZ = collisionCmp.collisionRadiusZ * 2.0f;
            const float footprintMin = std::min(fullX, fullZ);
            const float footprintMax = std::max(fullX, fullZ);
            if (footprintMin > 3.2f || footprintMax > 28.0f)
            {
                return;
            }
        }

        // Solo aplicar colision exacta a piezas finas de borde, salvo en glorietas.
        const float fullX = collisionCmp.collisionRadiusX * 2.0f;
        const float fullZ = collisionCmp.collisionRadiusZ * 2.0f;
        const float footprintMin = std::min(fullX, fullZ);
        const float footprintMax = std::max(fullX, fullZ);
        if (!allowWideExact && (footprintMin > 3.2f || footprintMax > 28.0f))
        {
            return;
        }

        entityManager.physics_comp.Add(entity, physicCmp);
        entityManager.collision_comp.Add(entity, collisionCmp);
    }

    void CreateStaticTrackCollider(EntityManager &entityManager, const Vector3D &center, float rotationDeg, float halfThickness,
                                   float halfHeight, float halfLength)
    {
        Entity *entity = entityManager.AddEntity();

        CMP::physic physicCmp{};
        physicCmp.position = center;
        physicCmp.axis_of_rotation = {0.f, 1.f, 0.f};
        physicCmp.speed = {0.f, 0.f, 0.f};
        physicCmp.acceleration = {0.f, 0.f, 0.f};
        physicCmp.force = {0.f, 0.f, 0.f};
        physicCmp.rotation = rotationDeg;
        physicCmp.friction = 0.f;
        physicCmp.mass = 1000000.f;
        physicCmp.maxSpeed = 0.f;
        physicCmp.moveForce = 0.f;

        CMP::colision collisionCmp{};
        collisionCmp.collisionRadiusX = halfThickness;
        collisionCmp.collisionRadiusY = halfHeight;
        collisionCmp.collisionRadiusZ = halfLength;
        collisionCmp.colliderOffset = {0.f, 0.f, 0.f};
        collisionCmp.canCollide = true;
        collisionCmp.isStatic = true;

        entityManager.physics_comp.Add(entity, physicCmp);
        entityManager.collision_comp.Add(entity, collisionCmp);
    }

    void BuildTrackBoundaryColliders(EntityManager &entityManager, const std::vector<Vector3D> &roadPath,
                                     const std::vector<float> &roadPathWidth)
    {
        if (roadPath.size() < 2)
        {
            return;
        }

        constexpr float kPi = 3.14159265359f;
        constexpr float kRadToDeg = 180.0f / kPi;
        constexpr float kWallThickness = 1.6f;
        constexpr float kWallHeight = 5.0f;
        constexpr float kBoundaryPadding = 7.5f;
        constexpr float kFinishBoundaryPaddingExtra = 2.5f;
        constexpr float kMinPointSeparation = 5.0f;
        constexpr float kMaxPointSeparation = 90.0f;
        constexpr float kMinPostHalfLength = 1.2f;
        constexpr float kMaxPostHalfLength = 8.0f;
        constexpr size_t kFinishBoundarySegments = 8;

        struct WallSample
        {
            Vector3D position;
            float width;
        };

        std::vector<WallSample> samples;
        samples.reserve(roadPath.size());

        for (size_t i = 0; i < roadPath.size(); ++i)
        {
            const Vector3D &point = roadPath[i];
            const float width = (i < roadPathWidth.size()) ? roadPathWidth[i] : 20.0f;

            if (!samples.empty())
            {
                const Vector3D delta = point - samples.back().position;
                const float distance = std::sqrt(delta.x_ * delta.x_ + delta.z_ * delta.z_);
                if (distance < kMinPointSeparation)
                {
                    continue;
                }

                // Evita unir puntos que vienen de saltos no continuos entre tiles.
                if (distance > kMaxPointSeparation)
                {
                    samples.push_back(WallSample{point, width});
                    continue;
                }
            }

            samples.push_back(WallSample{point, width});
        }

        if (samples.size() < 2)
        {
            return;
        }

        const float halfThickness = kWallThickness * 0.5f;
        const float halfHeight = kWallHeight * 0.5f;

        for (size_t i = 0; i + 1 < samples.size(); ++i)
        {
            const Vector3D segment = samples[i + 1].position - samples[i].position;
            const float segmentLength = std::sqrt(segment.x_ * segment.x_ + segment.z_ * segment.z_);
            if (segmentLength <= 0.001f || segmentLength > kMaxPointSeparation)
            {
                continue;
            }

            Vector3D tangent = segment;
            tangent.x_ /= segmentLength;
            tangent.y_ = 0.f;
            tangent.z_ /= segmentLength;

            // En curvas cerradas generamos mas subtramos para evitar huecos entre colliders.
            float curveSharpness = 0.0f;
            if (i > 0 && i + 2 < samples.size())
            {
                const Vector3D prevSegment = samples[i].position - samples[i - 1].position;
                const Vector3D nextSegment = samples[i + 2].position - samples[i + 1].position;
                const float prevLen = std::sqrt(prevSegment.x_ * prevSegment.x_ + prevSegment.z_ * prevSegment.z_);
                const float nextLen = std::sqrt(nextSegment.x_ * nextSegment.x_ + nextSegment.z_ * nextSegment.z_);
                if (prevLen > 0.001f && nextLen > 0.001f)
                {
                    const float prevX = prevSegment.x_ / prevLen;
                    const float prevZ = prevSegment.z_ / prevLen;
                    const float nextX = nextSegment.x_ / nextLen;
                    const float nextZ = nextSegment.z_ / nextLen;
                    const float dot = std::clamp(prevX * nextX + prevZ * nextZ, -1.0f, 1.0f);
                    curveSharpness = (1.0f - dot) * 0.5f;
                }
            }

            const float targetSubLength = std::clamp(14.0f - curveSharpness * 7.0f, 6.0f, 14.0f);
            const int subCount = std::max(1, static_cast<int>(std::ceil(segmentLength / targetSubLength)));

            const Vector3D right{tangent.z_, 0.f, -tangent.x_};
            const float prevWidth = (i > 0) ? samples[i - 1].width : samples[i].width;
            const float currWidth = (samples[i].width + samples[i + 1].width) * 0.5f;
            const float nextWidth = (i + 2 < samples.size()) ? samples[i + 2].width : samples[i + 1].width;
            const float segmentWidth = std::clamp((prevWidth + currWidth + nextWidth) / 3.0f, 16.0f, 32.0f);
            const bool nearFinishStart = i < kFinishBoundarySegments;
            const bool nearFinishEnd = samples.size() > kFinishBoundarySegments && i >= (samples.size() - kFinishBoundarySegments);
            const bool nearFinish = nearFinishStart || nearFinishEnd;
            const float boundaryPadding = kBoundaryPadding + (nearFinish ? kFinishBoundaryPaddingExtra : 0.0f);
            const float wallOffset = (segmentWidth * 0.5f) + (kWallThickness * 0.5f) + boundaryPadding;
            const float rotationDeg = std::atan2(tangent.x_, tangent.z_) * kRadToDeg;

            const float subLength = segmentLength / static_cast<float>(subCount);
            const float halfLength = std::clamp(subLength * 0.62f, kMinPostHalfLength, kMaxPostHalfLength);

            for (int sub = 0; sub < subCount; ++sub)
            {
                const float t0 = static_cast<float>(sub) / static_cast<float>(subCount);
                const float t1 = static_cast<float>(sub + 1) / static_cast<float>(subCount);
                const Vector3D subStart = samples[i].position + segment * t0;
                const Vector3D subEnd = samples[i].position + segment * t1;
                const Vector3D midpoint = (subStart + subEnd) * 0.5f;

                const Vector3D leftPoint = midpoint - right * wallOffset;
                const Vector3D rightPoint = midpoint + right * wallOffset;

                CreateStaticTrackCollider(entityManager, leftPoint, rotationDeg, halfThickness, halfHeight, halfLength);
                CreateStaticTrackCollider(entityManager, rightPoint, rotationDeg, halfThickness, halfHeight, halfLength);
            }
        }
    }

    void ShiftLaneWaypointsToRoadCenter(std::vector<Vector3D> &waypoints, TileSide side, float laneToCenterOffset)
    {
        if (waypoints.size() < 2 || side == CenterSide || laneToCenterOffset <= 0.0f)
        {
            return;
        }

        const float sideSign = (side == RightSide) ? -1.0f : 1.0f;

        for (size_t i = 0; i < waypoints.size(); ++i)
        {
            Vector3D tangent{};

            if (i == 0)
            {
                tangent = waypoints[1] - waypoints[0];
            }
            else if (i + 1 == waypoints.size())
            {
                tangent = waypoints[i] - waypoints[i - 1];
            }
            else
            {
                const Vector3D prevDir = Vector3D::Vector3Normalize(waypoints[i] - waypoints[i - 1]);
                const Vector3D nextDir = Vector3D::Vector3Normalize(waypoints[i + 1] - waypoints[i]);
                tangent = prevDir + nextDir;

                if (std::fabs(tangent.x_) < 0.0001f && std::fabs(tangent.z_) < 0.0001f)
                {
                    tangent = nextDir;
                }
            }

            const float len = std::sqrt(tangent.x_ * tangent.x_ + tangent.z_ * tangent.z_);
            if (len <= 0.0001f)
            {
                continue;
            }

            tangent.x_ /= len;
            tangent.y_ = 0.0f;
            tangent.z_ /= len;

            const Vector3D right{tangent.z_, 0.0f, -tangent.x_};
            waypoints[i].x_ += right.x_ * laneToCenterOffset * sideSign;
            waypoints[i].z_ += right.z_ * laneToCenterOffset * sideSign;
        }
    }
}

MapManager::MapManager(Vector2Int pos, Vector2Int sz, uint32_t seed) : position(pos), size(sz)
{
    // Inicializar RNG interno
    if (seed == 0) {
        // Singleplayer: usar dispositivo aleatorio
        rng = std::mt19937(std::random_device{}());
    } else {
        // Multiplayer: usar seed determinista
        rng = std::mt19937(seed);
    }
}

int MapManager::GetRandomInt(int min, int max)
{
    std::uniform_int_distribution<int> dist(min, max);
    return dist(rng);
}

void MapManager::Clear() {}

ComponentGroup MapManager::Load(EntityManager &entityManager, ModelLib &modelLib, int mapId)
{
    ComponentGroup waypointsGroup = ComponentGroup();
    // GET AND INIT DATA
    startTileDeclared = false;
    roadPath.clear();
    roadPathWidth.clear();
    std::vector<Vector3D> wallPath{};
    std::vector<float> wallPathWidth{};
    checkpointsPositions.clear();
    tiles.clear();
    tilesWP.clear();
    gridTiles.clear();
    gridTiles.reserve(size.getX() * size.getY());
    int index = 0;
    for (int y = 0; y < size.getY(); ++y)
    {
        for (int x = 0; x < size.getX(); ++x)
        {
            gridTiles.emplace_back(GridTile(-1, index, Vector2Int(x, y), 0));
            index++;
        }
    }
    File wayPointsFile = File();
    wayPointsFile.Load("Assets/Saves/System/Maps/WaypointsData.txt");
    int waypointsCount = wayPointsFile.objects.size();
    for (int i = 0; i < waypointsCount; i++)
    {
        TileWaypoints tileWP = TileWaypoints();
        tileWP.id = i;
        FileObject *object = wayPointsFile.GetObject(i);
        if (object != nullptr)
        {
            // Get tile type
            const std::string name = object->name;
            tileWP.tilesNames = object->Get<std::vector<std::string>>("tiles");
            std::vector<float> pointsF = object->Get<std::vector<float>>("points");
            tileWP.waypoints.reserve(pointsF.size() / 3);
            for (int j = 0; j < pointsF.size(); j += 3)
            {
                tileWP.waypoints.push_back({pointsF[j], pointsF[j + 1], pointsF[j + 2]});
            }
            if (name.find("HW") != std::string::npos)
            {
                tileWP.type = TileType::Highway;
            }
            else
            {
                tileWP.type = TileType::Road;
            }
            // Get tile shape
            if (name.find("STR") != std::string::npos) // Straight waypoints
            {
                tileWP.shape = TileShape::Straight;
            }
            if (name.find("CRV") != std::string::npos) // Curve waypoints
            {
                tileWP.shape = TileShape::Curved;
            }
            if (name.find("INTR") != std::string::npos) // Intersection waypoints
            {
                tileWP.shape = TileShape::Intersection;
            }
            // Get WP side
            if (name[name.size() - 1] == 'L')
            {
                tileWP.side = TileSide::LeftSide;
            }
            if (name[name.size() - 1] == 'R')
            {
                tileWP.side = TileSide::RightSide;
            }
        }
        tilesWP.insert({tileWP.id, tileWP});
    }
    std::vector<std::string> tilePaths = GetFilesRecursive("Assets/Map/Tiles", {".obj"});
    for (int i = 0; i < tilePaths.size(); i++)
    {
        Tile tile = Tile();
        tile.id = i;
        tile.path = tilePaths[i];
        tile.name = GetNameWithoutExtension(tilePaths[i]);
        for (const auto &wp : tilesWP)
        {
            for (const auto &tileName : wp.second.tilesNames)
            {
                if (tileName == tile.name)
                {
                    tile.waypointIds.push_back(wp.second.id);
                }
            }
        }
        tiles.insert({tile.id, tile});
    }

    int pathTileLength = 0;

    File mapTilesFile = File();

    if (mapTilesFile.Load("Assets/Saves/System/Maps/MapsData.txt"))
    {
        FileObject *mapObj = mapTilesFile.GetObject(mapId);
        std::string mapTilesStr = mapObj->GetRaw("tiles");

        mapTilesStr.erase(
            std::remove_if(mapTilesStr.begin(), mapTilesStr.end(), [](char c) { return c != 'R' && c != 'H' && c != '-'; }),
            mapTilesStr.end());

        int sizeX = mapObj->Get<int>("sizeX");
        int sizeY = mapObj->Get<int>("sizeY");

        int index = 0;

        for (int y = 1; y < sizeY + 1; ++y)
        {
            for (int x = 1; x < sizeX + 1; ++x)
            {
                int i = y * size.getX() + x;
                if (mapTilesStr[index] != '-')
                {
                    gridTiles[i].active = true;
                    pathTileLength++;
                }
                if (mapTilesStr[index] == 'H')
                {
                    gridTiles[i].isHighway = true;
                }
                index++;
            }
        }
    }
    else
    {
        gridTiles[1 * 7 + 1].active = true;
        gridTiles[1 * 7 + 2].active = true;
        gridTiles[1 * 7 + 3].active = true;

        gridTiles[2 * 7 + 3].active = true;
        gridTiles[2 * 7 + 3].isHighway = true;

        gridTiles[2 * 7 + 4].active = true;
        gridTiles[2 * 7 + 4].isHighway = true;

        gridTiles[2 * 7 + 5].active = true;
        gridTiles[2 * 7 + 5].isHighway = true;

        gridTiles[3 * 7 + 5].active = true;
        gridTiles[3 * 7 + 5].isHighway = true;

        gridTiles[4 * 7 + 5].active = true;
        gridTiles[4 * 7 + 5].isHighway = true;

        gridTiles[4 * 7 + 4].active = true;
        gridTiles[4 * 7 + 3].active = true;
        gridTiles[4 * 7 + 2].active = true;
        gridTiles[4 * 7 + 1].active = true;

        gridTiles[3 * 7 + 1].active = true;

        gridTiles[2 * 7 + 1].active = true;

        pathTileLength = 15;
    }

    for (int y = 0; y < size.getY(); ++y)
    {
        for (int x = 0; x < size.getX(); ++x)
        {
            int i = y * size.getX() + x;
            std::cout << gridTiles[i].active << "\t"; // or any field you want
        }
        std::cout << "\n";
    }
    GridTile *startTile = GetRandomStartTile();
    SetRandomTilesAsIntersection(static_cast<int>(pathTileLength * 0.05) * 0);
    if (startTile != nullptr)
    {
        startTile->isStart = true;
    }
    else
    {
        throw std::runtime_error("Start tile not found!");
    }

    // INSTANTIATE TILES
    const float tileSize = 400;
    const float tileOffset = 200;

    GridTile *currentTile = startTile;
    int pathIndex = 0;
    std::vector<int> pathTileIndexes{};

    Vector3D startWaypoint{}, startWaypoint2{};
    std::string lastTileDirectory{};

    for (int i = 0; i < gridTiles.size(); i++)
    {
        int x = currentTile->position.getX(); // column
        int y = currentTile->position.getY(); // row
        if (currentTile->active)
        {
            currentTile->isSet = true;
            currentTile->pathIndex = pathIndex;
            pathTileIndexes.push_back(currentTile->index);
            pathIndex++;
            Vector3D tilePosition = {x * tileSize + tileOffset, 0, y * tileSize + tileOffset};

            GridTile &left = GetTile(x - 1, y);
            GridTile &right = GetTile(x + 1, y);
            GridTile &up = GetTile(x, y - 1);
            GridTile &down = GetTile(x, y + 1);

            int rotation = 0;
            if (!right.isSet && right.active)
            {
                currentTile = &right;
            }
            else if (!left.isSet && left.active)
            {
                currentTile = &left;
            }
            else if (!up.isSet && up.active)
            {
                currentTile = &up;
            }
            else if (!down.isSet && down.active)
            {
                currentTile = &down;
            }
            else if (left.isStart || right.isStart || up.isStart || down.isStart)
            {
                break;
            }
        }
    }
    for (int i = 0; i < pathTileIndexes.size(); i++)
    {
        GridTile &gridTile = gridTiles[pathTileIndexes[i]];
        int x = gridTile.position.getX(); // column
        int y = gridTile.position.getY(); // row
        if (gridTile.active)
        {
            Vector3D tilePosition = {x * tileSize + tileOffset, 0, y * tileSize + tileOffset};

            GridTile &left = GetTile(x - 1, y);
            GridTile &right = GetTile(x + 1, y);
            GridTile &up = GetTile(x, y - 1);
            GridTile &down = GetTile(x, y + 1);

            int adjacencyMode = 0; // 0 none, 1 straight, 2 curved, 3 intersection
            int rotation = 0;

            TileShape tileShape{};
            TileSide tileSide{};

            if (gridTile.isIntersection)
            {
                adjacencyMode = 3;
                rotation = 0;
            }
            else if (left.active && right.active)
            {
                adjacencyMode = 1;
                rotation = 90;
            }
            else if (up.active && down.active)
            {
                adjacencyMode = 1;
                rotation = 0;
            }
            else
            {
                int adjacencyCount = (left.active ? 1 : 0) + (right.active ? 1 : 0) + (up.active ? 1 : 0) + (down.active ? 1 : 0);
                if (adjacencyCount == 2)
                {
                    adjacencyMode = 2;
                    if (left.active)
                    {
                        if (up.active)
                        {
                            rotation = 180;
                        }
                        else
                        {
                            rotation = -90;
                        }
                    }
                    else
                    {
                        if (up.active)
                        {
                            rotation = 90;
                        }
                        else
                        {
                            rotation = 0;
                        }
                    }
                }
            }
            if (right.active && right.pathIndex == gridTile.pathIndex + 1)
            {
                switch (adjacencyMode)
                {
                case 1:
                case 3:
                    tileSide = TileSide::RightSide;
                    break;
                case 2:
                    if (up.active)
                    {
                        tileSide = TileSide::RightSide;
                    }
                    else
                    {
                        tileSide = TileSide::RightSide;
                    }
                    break;
                }
            }
            else if (left.active && left.pathIndex == gridTile.pathIndex + 1)
            {
                switch (adjacencyMode)
                {
                case 1:
                case 3:
                    tileSide = TileSide::LeftSide;
                    break;
                case 2:
                    if (up.active)
                    {
                        tileSide = TileSide::LeftSide;
                    }
                    else
                    {
                        tileSide = TileSide::LeftSide;
                    }
                    break;
                }
            }
            else if (up.active && up.pathIndex == gridTile.pathIndex + 1)
            {
                switch (adjacencyMode)
                {
                case 1:
                case 3:
                    tileSide = TileSide::LeftSide;
                    break;
                case 2:
                    if (right.active)
                    {
                        tileSide = TileSide::LeftSide;
                    }
                    else
                    {
                        tileSide = TileSide::LeftSide;
                    }
                    break;
                }
            }
            else if (down.active && down.pathIndex == gridTile.pathIndex + 1)
            {
                switch (adjacencyMode)
                {
                case 1:
                case 3:
                    tileSide = TileSide::RightSide;
                    break;
                case 2:
                    if (right.active)
                    {
                        tileSide = TileSide::RightSide;
                    }
                    else
                    {
                        tileSide = TileSide::LeftSide;
                    }
                    break;
                }
            }

            gridTile.rotation = rotation;
            std::vector<ModelData *> models = {};
            std::string tileName{};
            if (!gridTile.isStart)
            {
                switch (adjacencyMode) // 0 none, 1 straight, 2 curved, 3 intersection
                {
                case 1:
                    tileName = modelLib.GetRandomDirectory(
                        "Assets/Map/Tiles/Straight_" + std::string(gridTile.isHighway ? "HW" : "RD"), rng, lastTileDirectory);
                    models = modelLib.GetAll(tileName, ".obj");
                    tileShape = TileShape::Straight;
                    break;
                case 2:
                    tileName = modelLib.GetRandomDirectory("Assets/Map/Tiles/Curved_" + std::string(gridTile.isHighway ? "HW" : "RD"), rng);
                    models = modelLib.GetAll(tileName, ".obj");
                    tileShape = TileShape::Curved;
                    break;
                case 3:
                    tileName = modelLib.GetRandomDirectory(
                        "Assets/Map/Tiles/Intersection_" + std::string(gridTile.isHighway ? "HW" : "RD"), rng, lastTileDirectory);
                    models = modelLib.GetAll(tileName, ".obj");
                    tileShape = TileShape::Intersection;
                    break;
                }
            }
            else
            {
                tileName = modelLib.GetRandomDirectory("Assets/Map/Tiles/Start", rng);
                models = modelLib.GetAll(tileName, ".obj");
                tileShape = TileShape::Straight;
            }
            lastTileDirectory = tileName;
            std::string tileTemplateName = GetTopDirectoryName(tileName);
            const bool isRoundaboutTile = Contains(tileTemplateName, "Roundabout");
            const bool isStartOpenCenterTile = (tileTemplateName == "Tile_Start_1");
            const bool isStraightRdTile = (tileTemplateName == "Tile_Straight_RD");
            const bool isStraightHwTile = (tileTemplateName == "Tile_Straight_HW");
            const bool useExactWallByModel = Contains(tileTemplateName, "Straight") || Contains(tileTemplateName, "Roundabout") ||
                                             Contains(tileTemplateName, "Slight_Curved") || isStartOpenCenterTile;
            tileName = tileTemplateName;
            std::vector<Vector3D> localWaypoints{};
            bool invertedX{}, invertedZ{};
            if (adjacencyMode == 2)
            {
                if (right.active && down.active)
                {
                    invertedX = true;
                }
                else if (left.active && down.active)
                {
                    invertedZ = true;
                }
                else if (left.active && up.active)
                {
                    invertedX = true;
                }
                else if (right.active && up.active)
                {
                    invertedZ = true;
                }
            }
            else
            {
                if (left.active && right.active)
                {
                    invertedZ = true;
                }
            }
            for (const auto &wpPair : tilesWP)
            {
                const auto &wp = wpPair.second;
                if (wp.shape != tileShape || wp.side != tileSide)
                {
                    continue;
                }
                for (const auto &thisTileName : wp.tilesNames)
                {
                    if (thisTileName == tileName)
                    {
                        // Load waypoints
                        localWaypoints =
                            TransformWaypoints(wp.waypoints, rotation, Vector3D(position.getX(), 0, position.getY()) + tilePosition,
                                               invertedX, invertedZ);
                        if (gridTile.isStart)
                        {
                            startWaypoint = localWaypoints[0];
                            startWaypoint2 = localWaypoints[localWaypoints.size() - 1];
                        }
                        break;
                    }
                }
                if (localWaypoints.size() > 0)
                {
                    break;
                }
            }
            if (localWaypoints.size() > 0)
            {
                std::vector<Vector3D> centeredWallWaypoints;
                std::vector<float> localWallWidths;

                auto loadWaypointsForSide = [&](TileSide desiredSide, std::vector<Vector3D> &outWaypoints)
                {
                    outWaypoints.clear();
                    for (const auto &wpPair : tilesWP)
                    {
                        const auto &candidateWp = wpPair.second;
                        if (candidateWp.shape != tileShape || candidateWp.side != desiredSide)
                        {
                            continue;
                        }

                        for (const auto &thisTileName : candidateWp.tilesNames)
                        {
                            if (thisTileName == tileName)
                            {
                                outWaypoints =
                                    TransformWaypoints(candidateWp.waypoints, rotation,
                                                       Vector3D(position.getX(), 0, position.getY()) + tilePosition,
                                                       invertedX, invertedZ);
                                return;
                            }
                        }
                    }
                };

                std::vector<Vector3D> leftLocalWaypoints{};
                std::vector<Vector3D> rightLocalWaypoints{};
                loadWaypointsForSide(LeftSide, leftLocalWaypoints);
                loadWaypointsForSide(RightSide, rightLocalWaypoints);

                if (!leftLocalWaypoints.empty() && !rightLocalWaypoints.empty() &&
                    leftLocalWaypoints.size() == rightLocalWaypoints.size())
                {
                    auto distXZ = [](const Vector3D &a, const Vector3D &b)
                    {
                        const float dx = a.x_ - b.x_;
                        const float dz = a.z_ - b.z_;
                        return std::sqrt(dx * dx + dz * dz);
                    };

                    const bool allowCircularOffset = (tileShape == TileShape::Curved || tileShape == TileShape::Intersection);
                    const size_t pointCount = leftLocalWaypoints.size();

                    auto sequenceCost = [&](const std::vector<Vector3D> &candidate, size_t offset)
                    {
                        float cost = 0.0f;
                        for (size_t i = 0; i < pointCount; ++i)
                        {
                            const size_t j = (i + offset) % pointCount;
                            cost += distXZ(leftLocalWaypoints[i], candidate[j]);
                        }
                        return cost;
                    };

                    auto findBestOffset = [&](const std::vector<Vector3D> &candidate)
                    {
                        size_t bestOffset = 0;
                        float bestCost = sequenceCost(candidate, 0);
                        if (allowCircularOffset)
                        {
                            for (size_t offset = 1; offset < pointCount; ++offset)
                            {
                                const float cost = sequenceCost(candidate, offset);
                                if (cost < bestCost)
                                {
                                    bestCost = cost;
                                    bestOffset = offset;
                                }
                            }
                        }
                        return std::pair<size_t, float>{bestOffset, bestCost};
                    };

                    const auto normalBest = findBestOffset(rightLocalWaypoints);

                    std::vector<Vector3D> reversedRight = rightLocalWaypoints;
                    std::reverse(reversedRight.begin(), reversedRight.end());
                    const auto reversedBest = findBestOffset(reversedRight);

                    const std::vector<Vector3D> *chosen = &rightLocalWaypoints;
                    size_t chosenOffset = normalBest.first;
                    if (reversedBest.second < normalBest.second)
                    {
                        chosen = &reversedRight;
                        chosenOffset = reversedBest.first;
                    }

                    centeredWallWaypoints.reserve(localWaypoints.size());
                    localWallWidths.reserve(localWaypoints.size());
                    for (size_t i = 0; i < localWaypoints.size(); ++i)
                    {
                        const Vector3D &a = leftLocalWaypoints[i];
                        const size_t j = (i + chosenOffset) % pointCount;
                        const Vector3D &b = (*chosen)[j];
                        centeredWallWaypoints.push_back((a + b) * 0.5f);

                        const float dx = a.x_ - b.x_;
                        const float dz = a.z_ - b.z_;
                        const float laneSpan = std::sqrt(dx * dx + dz * dz);
                        localWallWidths.push_back(std::clamp(laneSpan, 12.0f, 36.0f));
                    }
                }
                else
                {
                    // Fallback para tiles sin pareja L/R: aproximar centro desplazando la linea de carril.
                    centeredWallWaypoints = localWaypoints;
                    constexpr float kLaneToCenterOffset = 5.0f;
                    ShiftLaneWaypointsToRoadCenter(centeredWallWaypoints, tileSide, kLaneToCenterOffset);
                    localWallWidths.assign(centeredWallWaypoints.size(), 20.0f);
                }

                if (gridTile.isStart)
                {
                    checkpointsPositions.push_back(localWaypoints[1]);
                }
                else
                {
                    checkpointsPositions.push_back(localWaypoints[0]);
                    checkpointsPositions.push_back(localWaypoints[localWaypoints.size() - 1]);
                }

                if (!useExactWallByModel)
                {
                    wallPath.insert(wallPath.end(), centeredWallWaypoints.begin(), centeredWallWaypoints.end());
                    wallPathWidth.insert(wallPathWidth.end(), localWallWidths.begin(), localWallWidths.end());
                }
            }
            roadPath.insert(roadPath.end(), localWaypoints.begin(), localWaypoints.end());
            constexpr float kRoadFullWidth = 20.0f;
            roadPathWidth.insert(roadPathWidth.end(), localWaypoints.size(), kRoadFullWidth);
            if (models.size() > 0)
            {
                for (auto *model : models)
                {
                    if (model != nullptr)
                    {
                        Entity *en = entityManager.AddEntity();
                        CMP::render render_cmp = CMP::render();
                        render_cmp.model = &model->model;
                        render_cmp.position = Vector3D(position.getX(), 0, position.getY()) + tilePosition;
                        render_cmp.axis_of_rotation = {0, 1, 0};
                        render_cmp.rotation = gridTile.rotation;
                        render_cmp.color = 0x006400FF;
                        entityManager.render_comp.Add(en, render_cmp);

                        if (useExactWallByModel)
                        {
                            const bool forceOpenCenter = (isStartOpenCenterTile && IsStartOpenCenterModelName(model->name)) ||
                                                         (isStraightRdTile && IsStraightRdBarrierModelName(model->name)) ||
                                                         (isRoundaboutTile && IsRoundaboutBarrierModelName(model->name)) ||
                                                         (isRoundaboutTile && IsTemporaryDirectionalBarrierModelName(model->name));
                            const bool openCenterByThirds = (isRoundaboutTile && IsRoundaboutBarrierModelName(model->name)) ||
                                                            (isRoundaboutTile && IsTemporaryDirectionalBarrierModelName(model->name));
                            const bool forceFullExact = isStraightHwTile && IsStraightHwBarrierModelName(model->name);
                            if (isRoundaboutTile && IsTemporaryDirectionalBarrierModelName(model->name))
                            {
                                CMP::colision collisionCmp{};
                                if (BuildExactCollisionFromModel(render_cmp.model, model->name, render_cmp.scale, collisionCmp))
                                {
                                    AddTemporaryBarrierRoundaboutColliderChain(entityManager, render_cmp, collisionCmp);
                                }
                            }
                            else
                            {
                                AddExactWallModelColliderIfNeeded(entityManager, en, render_cmp, model->name,
                                                                  isRoundaboutTile || isStraightRdTile || isStraightHwTile,
                                                                  forceOpenCenter, openCenterByThirds, forceFullExact);
                            }
                        }
                    }
                }
            }
        }
    }
    CleanupPath();
    CleanupCheckpoints();
    if (startWaypoint.getX() > startWaypoint2.getX())
    {
        std::reverse(roadPath.begin(), roadPath.end());
        std::reverse(roadPathWidth.begin(), roadPathWidth.end());
        std::reverse(wallPath.begin(), wallPath.end());
        std::reverse(wallPathWidth.begin(), wallPathWidth.end());
        std::reverse(checkpointsPositions.begin(), checkpointsPositions.end());
    }

    BuildTrackBoundaryColliders(entityManager, wallPath, wallPathWidth);

    for (auto &waypoint : roadPath)
    {
        entityManager.waypoint_comp.AddToGroup(waypointsGroup, {waypoint.getX(), waypoint.getY(), waypoint.getZ()});
    }
    return waypointsGroup;
}
std::vector<Vector3D> MapManager::TransformWaypoints(const std::vector<Vector3D> &localPoints, float rotationYDegrees,
                                                     const Vector3D &worldPosition, bool invertedX, bool invertedZ)
{
    std::vector<Vector3D> result;
    result.reserve(localPoints.size());

    // Normalize rotation
    rotationYDegrees = NormalizeAngle(rotationYDegrees);
    const float rotationYRadians = rotationYDegrees * (3.14159265358979323846f / 180.0f);

    const float c = std::cos(rotationYRadians);
    const float s = std::sin(rotationYRadians);

    for (const auto &p : localPoints)
    {
        // Apply inversion FIRST (local space)
        float x = invertedZ ? -p.getX() : p.getX();
        float z = invertedX ? -p.getZ() : p.getZ();
        float y = p.getY(); // Y untouched (height)

        Vector3D out;

        // Rotate around Y
        out.setX(x * c - z * s);
        out.setY(y);
        out.setZ(x * s + z * c);

        // Translate to world
        out.addX(worldPosition.getX());
        out.addY(worldPosition.getY());
        out.addZ(worldPosition.getZ());

        result.push_back(out);
    }

    return result;
}
