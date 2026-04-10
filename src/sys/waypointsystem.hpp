#pragma once
#include <string>
#include <vector>

#include "../fachada/render.hpp"

struct EntityManager;
struct Entity;
struct ComponentGroup;

namespace CMP{
    struct waypoint;
    struct circuit;
}

namespace SYS{
    struct WaypointSystem{
        WaypointSystem() = default;

        WaypointSystem& operator=(WaypointSystem const&) = delete;
        WaypointSystem& operator=(WaypointSystem&&) = delete;
        WaypointSystem (WaypointSystem const&) = delete;
        WaypointSystem (WaypointSystem&&) = delete;

        ~WaypointSystem() = default;

        // Carga waypoints desde archivo para una entidad con componente circuit
         bool loadWaypoints(EntityManager &entityManager, CMP::circuit& circuit, ComponentGroup &waypointsList);
        
        // Actualiza followers de waypoints
        void update(EntityManager& entityManager, ComponentGroup &waypointsList);
        
        
    private:
        // Helper para parsear coordenadas desde archivo
        bool parseWaypointFile(const std::string& filePath, std::vector<CMP::waypoint>& waypoints, std::string& circuitName);
    };
}
