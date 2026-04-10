#include "waypointsystem.hpp"
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../cmp/waypoint.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>

namespace SYS
{

    bool WaypointSystem::parseWaypointFile(const std::string &filePath, std::vector<CMP::waypoint> &waypoints,
                                           std::string &circuitName)
    {
        waypoints.clear();

        std::ifstream file(filePath);
        if (!file.is_open())
        {
            std::cout << "Failed to open waypoints file: " << filePath << std::endl;
            return false;
        }

        std::string line;
        int lineNumber = 0;

        while (std::getline(file, line))
        {
            lineNumber++;

            // Skip empty lines
            if (line.empty())
                continue;

            std::replace(line.begin(), line.end(), ',', ' ');

            std::stringstream ss(line);
            std::string token;
            std::vector<float> coords;

            while (ss >> token)
            {
                try
                {
                    coords.push_back(std::stof(token));
                }
                catch (const std::exception &e)
                {
                    std::cout << "Error parsing line " << lineNumber << ": " << line << std::endl;
                    continue;
                }
            }

            if (coords.size() == 3)
            {
                // Blender: (x, y, z) upAsis Y Forward Asis -z
                // Convertir de Blender a raylib: (y, z, x)
                waypoints.emplace_back(coords[1], coords[2], coords[0]);
            }
            else
            {
                std::cout << "Invalid coordinate count on line " << lineNumber << ": " << line << std::endl;
            }
        }

        file.close();

        // Extract circuit name from file path
        size_t lastSlash = filePath.find_last_of('/');
        size_t lastDot = filePath.find_last_of('.');
        if (lastSlash != std::string::npos && lastDot != std::string::npos)
        {
            circuitName = filePath.substr(lastSlash + 1, lastDot - lastSlash - 1);
        }
        else
        {
            circuitName = "Unknown";
        }

        std::cout << "Loaded " << waypoints.size() << " waypoints for circuit: " << circuitName << std::endl;
        return !waypoints.empty();
    }

    bool WaypointSystem::loadWaypoints(EntityManager &entityManager, CMP::circuit &circuit, ComponentGroup &waypointsList)
    {
        /*if (!entity->HasComponent<CMP::circuit>())
        {
            std::cout << "Entity doesn't have circuit component" << std::endl;
            return false;
        }*/

        if (circuit.loaded)
        {
            std::cout << "Circuit already loaded: " << circuit.name << std::endl;
            return true;
        }

        std::vector<CMP::waypoint> waypoints;
        std::string name;
        if (parseWaypointFile(circuit.file_path, waypoints, name))
        {
            for (EcsTypes::key_type &wpKey : waypointsList.components)
            {
                entityManager.waypoint_comp.Unsafe_Remove(&wpKey);
            }
            waypointsList.components.clear();
            for (CMP::waypoint wp : waypoints)
            {
                waypointsList.components.push_back(entityManager.waypoint_comp.Add(wp));
            }
            circuit.name = name;
            circuit.loaded = true;
            std::cout << "Successfully loaded circuit: " << circuit.name << " with " << waypoints.size() << " waypoints" << std::endl;
            return true;
        }

        return false;
    }

    void WaypointSystem::update(EntityManager &entityManager, ComponentGroup &waypointsList)
    {
        // Primero, asegurarse de que los circuitos estén cargados
        // ================================================== POTENCIAL CODIGO CON ERRORES ===============================
        CMP::circuit *circuit = nullptr;
        entityManager.circuit_comp.ForEach(
            [&](CMP::circuit &circ)
            {
                if (!circ.loaded)
                {
                    loadWaypoints(entityManager, circ, waypointsList);
                }
                if (circ.loaded)
                {
                    circuit = &circ;
                }
            });
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponentPair<CMP::waypoint_follower, CMP::physic>())
                {
                    CMP::waypoint_follower *follower = entityManager.waypoint_follower_comp.Get(&en);
                    CMP::physic *physic = entityManager.physics_comp.Get(&en);
                    if (!follower->active)
                        return;

                    /*if (!circuit)
                    {
                        return;
                    }*/

                    auto &waypointsKeys = waypointsList;

                    if (waypointsKeys.components.empty())
                    {
                        return;
                    }

                    if (follower->current_waypoint >= static_cast<int>(waypointsKeys.components.size()))
                    {
                        if (follower->loop)
                        {
                            follower->current_waypoint = 0;
                        }
                        else
                        {
                            follower->active = false;
                            return;
                        }
                    }

                    const auto *targetWaypoint =
                        entityManager.waypoint_comp.GetByKey(waypointsKeys.GetComponentKeyByIndex(follower->current_waypoint));
                    if (!targetWaypoint)
                    {
                        return;
                    }
                    Vector3D targetPos = targetWaypoint->position;
                    Vector3D currentPos = physic->position;

                    // Calcular dirección y distancia
                    Vector3D direction = Vector3D::Vec3Resta(targetPos, currentPos);
                    float distance = Vector3D::Vec3Length(direction);

                    if (distance > follower->arrival_distance)
                    {
                        if (en.HasComponent<CMP::seek>())
                        {
                            Vector3D seekTarget = targetPos;

                            // Lookahead: apuntar hacia un punto adelantado del siguiente tramo
                            // para que el bot anticipe mejor curvas.
                            if (waypointsKeys.components.size() > 1)
                            {
                                int nextWaypoint = follower->current_waypoint + 1;
                                if (nextWaypoint >= static_cast<int>(waypointsKeys.components.size()))
                                {
                                    nextWaypoint = follower->loop ? 0 : follower->current_waypoint;
                                }

                                const auto *nextWp =
                                    entityManager.waypoint_comp.GetByKey(waypointsKeys.GetComponentKeyByIndex(nextWaypoint));

                                if (nextWp)
                                {
                                    Vector3D segment = nextWp->position - targetPos;
                                    segment.y_ = 0.f;
                                    float segmentLen = segment.magnitud();

                                    if (segmentLen > Math::MATH_EPSILON)
                                    {
                                        float invSegmentLen = 1.f / segmentLen;
                                        Vector3D segmentDir = segment * invSegmentLen;

                                        Vector3D toCurrentWp = targetPos - currentPos;
                                        toCurrentWp.y_ = 0.f;
                                        float toCurrentLen = toCurrentWp.magnitud();

                                        float dot = 1.f;
                                        if (toCurrentLen > Math::MATH_EPSILON)
                                        {
                                            float invToCurrentLen = 1.f / toCurrentLen;
                                            Vector3D toCurrentDir = toCurrentWp * invToCurrentLen;
                                            dot = std::clamp(Vector3D::dot(toCurrentDir, segmentDir), -1.f, 1.f);
                                        }

                                        float curveFactor = 1.f - dot; // 0 recta, mayor en curva
                                        float speed = physic->speed.magnitud();
                                        float baseLookAhead = std::clamp(speed * 0.22f, 2.f, 9.f);
                                        float curveScale = std::clamp(1.f - curveFactor * 0.45f, 0.35f, 1.f);
                                        float lookAhead = std::min(segmentLen * 0.55f, baseLookAhead * curveScale);

                                        seekTarget = targetPos + segmentDir * lookAhead;
                                    }
                                }
                            }

                            entityManager.seek_comp.Get(&en)->seekPosition = seekTarget;
                        }
                    }
                    else
                    {
                        // Llegó al waypoint
                        follower->current_waypoint++;
                        if (follower->current_waypoint >= static_cast<int>(waypointsKeys.components.size()))
                        {
                            if (follower->loop)
                            {
                                follower->current_waypoint = 0;
                            }
                            else
                            {
                                follower->active = false;
                            }
                        }
                    }
                }
            });
    }

    
} // namespace SYS
