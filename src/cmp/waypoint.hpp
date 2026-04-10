#pragma once

#include <string>
#include "../Types/Vector3D.hpp"

namespace CMP {
    struct waypoint {
        Vector3D position;
        float radius{0.5f}; // Radio para detección de llegada
        
        waypoint() = default;
        waypoint(float x, float y, float z) : position{x, y, z} {}
        waypoint(Vector3D pos) : position{pos} {}
    };

    struct waypoint_follower {
        int current_waypoint{0};
        float speed{0.1f};
        float arrival_distance{0.5f}; // Distancia para considerar llegado
        bool loop{true}; // Si vuelve al inicio al terminar
        bool active{true};
        
        // Para debugging
        bool show_debug{true};
    };

    struct circuit {
        std::string name;
        std::string file_path;
        bool loaded{false};
        
        circuit() = default;
        circuit(const std::string& n, const std::string& path) : name{n}, file_path{path} {}
    };
}
