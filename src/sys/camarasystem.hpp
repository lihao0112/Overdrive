#pragma once

#include "../fachada/camera/Camera.hpp"
#include "../Types/Vector3D.hpp"
#include "../cmp/camara.hpp"
#include <memory>


struct EntityManager;
struct Entity;
namespace NM{
    struct NeverMind;
}

namespace SYS{
    struct CamaraSystem{
        CamaraSystem();
        void update(EntityManager& entityManager, float deltaTime, Entity* playerEntity = nullptr);
        void begin_3d( NM::NeverMind const& renderer );
        void end_3d();

        CamaraSystem& operator=(CamaraSystem const&) = delete;
        CamaraSystem& operator=(CamaraSystem &&) = delete;
        CamaraSystem (CamaraSystem const&) = delete;
        CamaraSystem (CamaraSystem &&) = delete;


    private:
        std::unique_ptr< NM::Camera> camera;
        
        // Métodos auxiliares para diferentes modos de cámara
        void updateThirdPersonCamera(CMP::camara* cam, const Vector3D& entityPos, 
                                    const Vector3D& forwardDir, const Vector3D& rightDir, const Vector3D& upDir,
                                    float speed, float turnInput, bool isDrifting, bool isNitroActive, float deltaTime, bool isPlayer);
        
        void updateFirstPersonCamera(CMP::camara* cam, const Vector3D& entityPos, 
                                    const Vector3D& forwardDir, const Vector3D& rightDir, const Vector3D& upDir, float deltaTime, bool isPlayer);
        
        void updateTopDownCamera(CMP::camara* cam, const Vector3D& entityPos, 
                                const Vector3D& forwardDir, const Vector3D& rightDir, const Vector3D& upDir, float deltaTime);
        
        void applyCameraEffects(CMP::camara* cam, float deltaTime, float speed, bool isNitroActive, bool isDrifting);
        
        Vector3D applyCameraShake(CMP::camara* cam, const Vector3D& basePosition, float deltaTime);
    };
}
