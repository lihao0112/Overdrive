#include "collisionsystem.hpp"

#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../Types/Vector3D.hpp"
#include "../fachada/render.hpp"

#include <cmath>
#include <vector>

namespace SYS
{
    void CollisionSystem::update(EntityManager &entityManager)
    {
        std::vector<PHX::CollisionBodyView> bodies;
        bodies.reserve(256);

        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (!en.HasComponentPair<CMP::physic, CMP::colision>())
                {
                    return;
                }

                CMP::physic *phys = entityManager.physics_comp.Get(&en);
                CMP::colision *col = entityManager.collision_comp.Get(&en);
                if (phys == nullptr || col == nullptr || !col->canCollide)
                {
                    return;
                }

                bodies.push_back(PHX::CollisionBodyView{.body = phys, .collider = col});
            });

        engine.Step(bodies);
    }

    void CollisionSystem::renderHitboxes(EntityManager &entityManager, NM::NeverMind *render)
    {
        if (!showHitboxes)
            return;

        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponentPair<CMP::physic, CMP::colision>())
                {
                    CMP::physic *phy = entityManager.physics_comp.Get(&en);
                    CMP::colision *col = entityManager.collision_comp.Get(&en);
                    if (!col->canCollide)
                    {
                        return;
                    }

                    float halfWidthX = col->collisionRadiusX;
                    float halfDepthZ = col->collisionRadiusZ;
                    float halfHeight = col->collisionRadiusY;

                    float rad = phy->rotation * Math::MATH_DEG2RAD;
                    float cosR = static_cast<float>(std::cos(rad));
                    float sinR = static_cast<float>(std::sin(rad));

                    float rightX = cosR;
                    float rightZ = -sinR;
                    float forwardX = sinR;
                    float forwardZ = cosR;

                    Vector3D center;
                    center.x_ = phy->position.x_ + col->colliderOffset.x_ * rightX + col->colliderOffset.z_ * forwardX;
                    center.y_ = phy->position.y_ + col->colliderOffset.y_;
                    center.z_ = phy->position.z_ + col->colliderOffset.x_ * rightZ + col->colliderOffset.z_ * forwardZ;

                    Vector3D corners[8];
                    Vector3D localCorners[8] = {{-halfWidthX, -halfHeight, -halfDepthZ}, {halfWidthX, -halfHeight, -halfDepthZ},
                                                {halfWidthX, -halfHeight, halfDepthZ},   {-halfWidthX, -halfHeight, halfDepthZ},
                                                {-halfWidthX, halfHeight, -halfDepthZ},  {halfWidthX, halfHeight, -halfDepthZ},
                                                {halfWidthX, halfHeight, halfDepthZ},    {-halfWidthX, halfHeight, halfDepthZ}};

                    for (int i = 0; i < 8; ++i)
                    {
                        Vector3D local = localCorners[i];
                        Vector3D rotated;
                        rotated.x_ = local.x_ * rightX + local.z_ * forwardX;
                        rotated.y_ = local.y_;
                        rotated.z_ = local.x_ * rightZ + local.z_ * forwardZ;
                        corners[i] = center + rotated;
                    }

                    if (render)
                    {
                        for (int i = 0; i < 4; ++i)
                        {
                            int next = (i + 1) % 4;
                            render->DrawLine3D(corners[i], corners[next]);
                        }

                        for (int i = 4; i < 8; ++i)
                        {
                            int next = 4 + ((i - 4 + 1) % 4);
                            render->DrawLine3D(corners[i], corners[next]);
                        }

                        for (int i = 0; i < 4; ++i)
                        {
                            render->DrawLine3D(corners[i], corners[i + 4]);
                        }
                    }
                }
            });
    }

    void CollisionSystem::resolveCollisions(EntityManager &entityManager)
    {
        // Segunda pasada: detectar colisiones entre entidades (OBB - rectángulos rotados)
        std::vector<Entity *> physicsEntities;
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponentPair<CMP::physic, CMP::colision>())
                {
                    CMP::colision *col = entityManager.collision_comp.Get(&en);
                    if (col->canCollide)
                    {
                        physicsEntities.push_back(&en);
                    }
                }
            });
        for (size_t i = 0; i < physicsEntities.size(); ++i)
        {
            for (size_t j = i + 1; j < physicsEntities.size(); ++j)
            {
                // Obtener referencias a las entidades
                Entity* entityA = physicsEntities[i];
                Entity* entityB = physicsEntities[j];
                
                // Verificar si alguna de las entidades es un proyectil (tiene componente Item)
                bool entityAIsProjectile = entityA->HasComponent<CMP::Item>();
                bool entityBIsProjectile = entityB->HasComponent<CMP::Item>();
                
                // Si ambas son proyectiles, ignorar colisión (proyectiles no colisionan entre sí)
                if (entityAIsProjectile && entityBIsProjectile)
                {
                    continue;
                }
                
                if ((entityAIsProjectile && !entityBIsProjectile) || 
                    (!entityAIsProjectile && entityBIsProjectile))
                {
                    continue;
                }
            
                auto &physA = *entityManager.physics_comp.Get(physicsEntities[i]);
                auto &physB = *entityManager.physics_comp.Get(physicsEntities[j]);
                auto &colA = *entityManager.collision_comp.Get(physicsEntities[i]);
                auto &colB = *entityManager.collision_comp.Get(physicsEntities[j]);

                // Detección de colisión OBB simplificada usando círculos conservadores
                // (para rendimiento, usamos círculo que engloba el rectángulo)
                float radA = physA.rotation * Math::MATH_DEG2RAD;
                float radB = physB.rotation * Math::MATH_DEG2RAD;

                // Vectores forward y right de A
                float forwardAx = static_cast<float>(sin(radA));
                float forwardAz = static_cast<float>(cos(radA));
                float rightAx = forwardAz;
                float rightAz = -forwardAx;

                // Vectores forward y right de B
                float forwardBx = static_cast<float>(sin(radB));
                float forwardBz = static_cast<float>(cos(radB));
                float rightBx = forwardBz;
                float rightBz = -forwardBx;

                // Aplicar offset local del hitbox a los centros
                float centerAx = physA.position.x_ + colA.colliderOffset.x_ * rightAx + colA.colliderOffset.z_ * forwardAx;
                float centerAz = physA.position.z_ + colA.colliderOffset.x_ * rightAz + colA.colliderOffset.z_ * forwardAz;
                float centerBx = physB.position.x_ + colB.colliderOffset.x_ * rightBx + colB.colliderOffset.z_ * forwardBx;
                float centerBz = physB.position.z_ + colB.colliderOffset.x_ * rightBz + colB.colliderOffset.z_ * forwardBz;

                float dx = centerBx - centerAx;
                float dz = centerBz - centerAz;
                float distSq = dx * dx + dz * dz;

                // Radio conservador: diagonal del rectángulo
                float radiusA = static_cast<float>(
                    sqrt(colA.collisionRadiusX * colA.collisionRadiusX + colA.collisionRadiusZ * colA.collisionRadiusZ));
                float radiusB = static_cast<float>(
                    sqrt(colB.collisionRadiusX * colB.collisionRadiusX + colB.collisionRadiusZ * colB.collisionRadiusZ));
                float radiusSum = radiusA + radiusB;

                // Primero verificar con círculos (rápido)
                if (distSq < (radiusSum * radiusSum))
                {
                    // Posible colisión - hacer prueba OBB más precisa
                    // Vector entre centros
                    float dx = centerBx - centerAx;
                    float dz = centerBz - centerAz;

                    // SAT (Separating Axis Theorem) simplificado - probar 4 ejes
                    // Eje 1: right de A
                    float proj1A = colA.collisionRadiusX;
                    float proj1B = std::abs(colB.collisionRadiusX * (rightAx * rightBx + rightAz * rightBz)) +
                                   std::abs(colB.collisionRadiusZ * (rightAx * forwardBx + rightAz * forwardBz));
                    float dist1 = std::abs(dx * rightAx + dz * rightAz);
                    if (dist1 > proj1A + proj1B)
                        continue;

                    // Eje 2: forward de A
                    float proj2A = colA.collisionRadiusZ;
                    float proj2B = std::abs(colB.collisionRadiusX * (forwardAx * rightBx + forwardAz * rightBz)) +
                                   std::abs(colB.collisionRadiusZ * (forwardAx * forwardBx + forwardAz * forwardBz));
                    float dist2 = std::abs(dx * forwardAx + dz * forwardAz);
                    if (dist2 > proj2A + proj2B)
                        continue;

                    // Eje 3: right de B
                    float proj3A = std::abs(colA.collisionRadiusX * (rightBx * rightAx + rightBz * rightAz)) +
                                   std::abs(colA.collisionRadiusZ * (rightBx * forwardAx + rightBz * forwardAz));
                    float proj3B = colB.collisionRadiusX;
                    float dist3 = std::abs(dx * rightBx + dz * rightBz);
                    if (dist3 > proj3A + proj3B)
                        continue;

                    // Eje 4: forward de B
                    float proj4A = std::abs(colA.collisionRadiusX * (forwardBx * rightAx + forwardBz * rightAz)) +
                                   std::abs(colA.collisionRadiusZ * (forwardBx * forwardAx + forwardBz * forwardAz));
                    float proj4B = colB.collisionRadiusZ;
                    float dist4 = std::abs(dx * forwardBx + dz * forwardBz);
                    if (dist4 > proj4A + proj4B)
                        continue;

                    // Hay colisión - separar por el vector más corto
                    float dist = static_cast<float>(sqrt(distSq));
                    if (dist < 0.001f)
                        dist = 0.001f;

                    float nx = dx / dist;
                    float nz = dz / dist;

                    // Separar (usando círculos para simplificar la respuesta)
                    float overlap = radiusSum - dist;
                    float sep = overlap * 0.5f;
                    physA.position.x_ -= nx * sep;
                    physA.position.z_ -= nz * sep;
                    physB.position.x_ += nx * sep;
                    physB.position.z_ += nz * sep;
                }
            }
        }
    }
} // namespace SYS
