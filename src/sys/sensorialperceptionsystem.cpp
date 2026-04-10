#include "sensorialperceptionsystem.hpp"
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"

#include <limits>
#include <cmath>

namespace SYS
{
    void SensorialPerSystem::update(EntityManager &entityManager)
    {
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponent<CMP::percepcion_sensorial>())
                {
                    CMP::percepcion_sensorial *sen = entityManager.sensorial_perception_comp.Get(&en);
                    vista(entityManager, &en, *sen);
                    contains(&en, *sen, entityManager);
                }
            });
    }

    void SensorialPerSystem::vista(EntityManager &entityManager, Entity *e, CMP::percepcion_sensorial &sen)
    {
        // Calcular el rango de vision de la entidad.
        //__________________________________________________________
        // Calcularlo en base al angulo de vision y la longitud
        //__________________________________________________________

        //__________________________________________________________
        // Para ello necesito el forward del coche
        // para que sea una posicion relativa.
        //__________________________________________________________
        // Luego, calculo donde deberian de estan los puntos
        // del cono para la vision.
        //

        if (e->HasComponent<CMP::physic>())
        {
            auto *phy = entityManager.physics_comp.Get(e);
            float rot = phy->rotation * 3.14f / 180.0f; // en radianes
            Vector3D unitForward = {static_cast<float>(sin(rot)), 0, static_cast<float>(cos(rot))};
            Vector3D visionForward = unitForward * sen.longitud;

            sen.punto1 = phy->position;
            sen.punto1.y_ = 1;
            sen.punto3 = sen.punto2 = sen.punto1 + visionForward;

            // En este punto ya se ha calculado los vectores con
            // una distancia de x longitud.
            //__________________________________________________________
            //__________________________________________________________
            // Ahora hay que calcular su posicion, pero rotado respecto a
            // la posicion del coche entidad que tiene este sistema

            float campoV = sen.campoVision * 3.14f / 180.0f / 2.0f;

            // float campoV = sen.campoVision ;
            sen.punto2 -= sen.punto1;
            sen.punto3 -= sen.punto1;

            sen.punto2 = {static_cast<float>(sen.punto2.x_ * cos(campoV) - sen.punto2.z_ * sin(campoV)), sen.punto2.y_,
                          static_cast<float>(sen.punto2.x_ * sin(campoV) + sen.punto2.z_ * cos(campoV))};

            sen.punto3 = {static_cast<float>(sen.punto3.x_ * cos(-campoV) - sen.punto3.z_ * sin(-campoV)), sen.punto3.y_,
                          static_cast<float>(sen.punto3.x_ * sin(-campoV) + sen.punto3.z_ * cos(-campoV))};

            sen.punto2 += sen.punto1;
            sen.punto3 += sen.punto1;
        }
    }

    void SensorialPerSystem::contains(Entity *e, CMP::percepcion_sensorial &sen, EntityManager &entityManager)
    {
        Vector3D AB /* vector de punto1 y punto2*/ = {sen.punto2.x_ - sen.punto1.x_, sen.punto2.y_ - sen.punto1.y_,
                                                      sen.punto2.z_ - sen.punto1.z_},
                    AC /* vector de punto1 y punto3*/ = {sen.punto3.x_ - sen.punto1.x_, sen.punto3.y_ - sen.punto1.y_,
                                                         sen.punto3.z_ - sen.punto1.z_},
                    AP;

        float     /*productos escalares*/
            dot00 /*AC * AC*/
            =

                AC.x_ * AC.x_ + AC.y_ * AC.y_ + AC.z_ * AC.z_

            ,
            dot01 /*AC * AB*/ =

                AC.x_ * AB.x_ + AC.y_ * AB.y_ + AC.z_ * AB.z_

            //__________________________________________________
            ,
                  dot02 /*AC * AP*/
            //__________________________________________________
            ,
                  dot11 /*AB * AB*/ =

                      AB.x_ * AB.x_ + AB.y_ * AB.y_ + AB.z_ * AB.z_

            //__________________________________________________
            ,
                  dot12 /*AB * AP*/
            //__________________________________________________
            ,
                  den /* dot00 * dot11 - dot01 * dot01 */ = dot00 * dot11 - dot01 * dot01
            //__________________________________________________
            ,
                  u, v;
        //__________________________________________________
        CMP::physic *ePhysic = entityManager.physics_comp.Get(e);
        bool foundTarget = false;
        float bestScore = std::numeric_limits<float>::max();
        float bestDistance = std::numeric_limits<float>::max();
        Vector3D bestPosition{};
        Vector3D bestSpeed{};

        // Forward de la entidad para estimar riesgo de colision frontal.
        float rot = ePhysic->rotation * 3.14f / 180.0f;
        Vector3D forward = {static_cast<float>(sin(rot)), 0.f, static_cast<float>(cos(rot))};

        entityManager.physics_comp.ForEach(
            [&](CMP::physic &physic)
            {
                if (&physic != ePhysic)
                {
                    auto &e2posi = physic.position;
                    //__________________________________________________
                    AP /* vector de v1 y punto exterior*/ = {e2posi.x_ - sen.punto1.x_, e2posi.y_ - sen.punto1.y_,
                                                             e2posi.z_ - sen.punto1.z_};
                    //__________________________________________________
                    dot02 =

                        AC.x_ * AP.x_ + AC.y_ * AP.y_ + AC.z_ * AP.z_

                        ,
                    dot12 =

                        AB.x_ * AP.x_ + AB.y_ * AP.y_ + AB.z_ * AP.z_;

                    //__________________________________________________
                    if (den != 0)
                    {
                        u =

                            (dot11 * dot02 - dot01 * dot12) / den

                            ,
                        v = (dot00 * dot12 - dot01 * dot02) / den;
                    }
                    else
                        u = 0, v = 0;

                    //__________________________________________________
                    
                    bool insideTriangle = (u > 0 && v > 0 && u + v <= 1);

                    if (insideTriangle)
                    {
                        float distanceToTarget = ePhysic->position.Distance(e2posi);
                        Vector3D toTarget = e2posi - ePhysic->position;
                        Vector3D relativeVelocity = ePhysic->speed - physic.speed;

                        float forwardGap = Vector3D::dot(forward, toTarget);
                        float closingSpeed = Vector3D::dot(forward, relativeVelocity);

                        // Menor score = mayor prioridad de evasión.
                        // Si hay cierre frontal, priorizar por tiempo de colisión.
                        // Si no, mantener la lógica de proximidad.
                        float candidateScore = distanceToTarget;
                        if (forwardGap > 0.f && closingSpeed > 0.25f)
                        {
                            float ttc = forwardGap / closingSpeed;
                            float ttcScore = ttc * 6.0f;
                            if (ttcScore < candidateScore)
                            {
                                candidateScore = ttcScore;
                            }
                        }

                        if (candidateScore < bestScore)
                        {
                            bestScore = candidateScore;
                            foundTarget = true;
                            bestDistance = distanceToTarget;
                            bestPosition = e2posi;
                            bestSpeed = physic.speed;
                        }
                    }
                        
                }
            });

        if (e->HasComponent<CMP::collision_avoidance>())
        {
            auto &avoid = *entityManager.collision_avoidance_comp.Get(e);
            if (foundTarget)
            {
                avoid.distance = bestDistance;
                avoid.avoid_position = bestPosition;
                avoid.target_speed = bestSpeed;
                avoid.targetSideOnly = false;
            }
            else
            {
                avoid.distance = 0.f;
                avoid.targetSideOnly = false;
            }
        }

        sen.color = foundTarget ? 0x00FF00FF : 0xFF0000FF;
    }

    

} // namespace SYS