#include "raycastcollisionsystem.hpp"
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../Types/Vector3D.hpp"
#include "../fachada/render.hpp"
#include <cmath>
#include <cstdio>
#include <vector>

namespace SYS
{
    CMP::RaycastHit RaycastCollisionSystem::raycast(const CMP::RaycastRequest &request, EntityManager &entityManager) const
    {
        std::vector<PHX::RaycastBodyView> bodies;
        bodies.reserve(256);

        int entityIndex = 0;
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (!en.HasComponentPair<CMP::physic, CMP::colision>())
                {
                    entityIndex++;
                    return;
                }

                CMP::physic *body = entityManager.physics_comp.Get(&en);
                CMP::colision *collider = entityManager.collision_comp.Get(&en);
                bodies.push_back(PHX::RaycastBodyView{.body = body, .collider = collider, .entityId = entityIndex});
                entityIndex++;
            });

        return engine.Cast(request, bodies);
    }

    void RaycastCollisionSystem::updateRaycast(Entity *playerEntity, EntityManager &entityManager)
    {
        // === RAYCAST PARA DETECCIÓN DE COLISIONES ===
        if (playerEntity && playerEntity->HasComponent<CMP::physic>())
        {
            auto *phy = entityManager.physics_comp.Get(playerEntity);

            // Calcular el índice del jugador en el EntityManager
            int playerIndex = 0;
            EcsTypes::key_type *playerKey = entityManager.entities.GetKey(playerEntity->id);
            if (playerKey)
            {
                playerIndex = playerKey->index;
            }

            // Crear rayo hacia adelante
            CMP::RaycastRequest rayRequest;
            rayRequest.origin = phy->position;
            rayRequest.direction = phy->dir;
            rayRequest.maxDistance = 15.0f;
            rayRequest.ignoreEntityId = playerIndex; // Ignorar al propio jugador
            rayRequest.checkTerrain = false;
            rayRequest.calculateReflection = true;  // Habilitar cálculo de reflexión
            rayRequest.calculateRefraction = false; // Desactivar refracción por ahora

            std::vector<PHX::RaycastBodyView> bodies;
            bodies.reserve(256);

            int entityIndex = 0;
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (!en.HasComponentPair<CMP::physic, CMP::colision>())
                    {
                        entityIndex++;
                        return;
                    }

                    CMP::physic *body = entityManager.physics_comp.Get(&en);
                    CMP::colision *collider = entityManager.collision_comp.Get(&en);
                    bodies.push_back(PHX::RaycastBodyView{.body = body, .collider = collider, .entityId = entityIndex});
                    entityIndex++;
                });

            // Ejecutar raycast en motor desacoplado
            CMP::RaycastHit hit = engine.Cast(rayRequest, bodies);

            // Guardar para visualización
            lastRayRequest = rayRequest;
            lastRayHit = hit;

            // Mostrar en terminal si cambia el estado
            if (hit.hit != isColliding)
            {
                if (hit.hit)
                {
                    printf("[RAYCAST] COLLISION DETECTED! Distance: %.2f\n", hit.distance);
                }
                else
                {
                    printf("[RAYCAST] No collision\n");
                }
            }

            // Guardar estado de colisión
            isColliding = hit.hit;
            if (hit.hit)
            {
                collisionDistance = hit.distance;
            }
        }
    }

    void RaycastCollisionSystem::renderRaycast(NM::NeverMind *render)
    {
        // === VISUALIZACIÓN DE RAYCAST ===
        if (!showRaycast)
            return;

        // Origen del rayo con offset en Y
        Vector3D rayOrigin = lastRayRequest.origin + Vector3D(0.0f, 1.5f, 0.0f);

        // Dirección del rayo (normalizar)
        Vector3D rayDirection = lastRayRequest.direction;
        float dirMag = static_cast<float>(
            sqrt(rayDirection.x_ * rayDirection.x_ + rayDirection.y_ * rayDirection.y_ + rayDirection.z_ * rayDirection.z_));
        if (dirMag > 0.001f)
        {
            rayDirection.x_ /= dirMag;
            rayDirection.y_ /= dirMag;
            rayDirection.z_ /= dirMag;
        }

        if (lastRayHit.hit)
        {
            // Punto de impacto
            Vector3D hitPoint = lastRayHit.hitPoint;

            // Normal (normalizar)
            Vector3D normal = lastRayHit.normal;
            float normalMag = static_cast<float>(sqrt(normal.x_ * normal.x_ + normal.y_ * normal.y_ + normal.z_ * normal.z_));
            if (normalMag > 0.001f)
            {
                normal.x_ /= normalMag;
                normal.y_ /= normalMag;
                normal.z_ /= normalMag;
            }

            // Renderizar rayos si está disponible
            if (render)
            {
                // Dibujar rayo principal (azul)
                render->DrawLine3D(rayOrigin, hitPoint);

                // Dibujar normal en punto de impacto (verde)
                Vector3D normalEnd = hitPoint + (normal * 2.0f);
                render->DrawLine3D(hitPoint, normalEnd);

                // Dibujar rayo reflejado si existe (rojo)
                Vector3D reflectedDir = lastRayHit.reflectedDir;
                float reflMag = static_cast<float>(
                    sqrt(reflectedDir.x_ * reflectedDir.x_ + reflectedDir.y_ * reflectedDir.y_ + reflectedDir.z_ * reflectedDir.z_));

                if (reflMag > 0.001f)
                {
                    reflectedDir.x_ /= reflMag;
                    reflectedDir.y_ /= reflMag;
                    reflectedDir.z_ /= reflMag;
                    Vector3D reflectedEnd = hitPoint + (reflectedDir * lastRayRequest.maxDistance);
                    render->DrawLine3D(hitPoint, reflectedEnd);
                }
            }
        }
        else
        {
            // Calcular fin del rayo sin colisión
            Vector3D rayEnd = rayOrigin + (rayDirection * lastRayRequest.maxDistance);

            // Renderizar rayo sin colisión si está disponible
            if (render)
            {
                render->DrawLine3D(rayOrigin, rayEnd);
            }
        }
    }

} // namespace SYS
