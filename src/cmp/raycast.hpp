#pragma once

#include "../Types/Vector3D.hpp"

namespace CMP
{
    // Resultado de un raycast
    struct RaycastHit
    {
        bool hit{false};
        float distance{0.0f};
        Vector3D hitPoint;
        Vector3D normal;
        int targetEntityId{-1};
        
        // Rayos reflejados y refractados
        Vector3D reflectedDir;
        Vector3D refractedDir;
        float reflectionIntensity{0.8f};
        float refractionIntensity{0.0f};
    };

    // Estructura para definir un raycast
    struct RaycastRequest
    {
        Vector3D origin;
        Vector3D direction;
        float maxDistance{100.0f};
        int ignoreEntityId{-1};
        bool checkTerrain{false};
        bool calculateReflection{true};
        bool calculateRefraction{false};
    };

} // namespace CMP
