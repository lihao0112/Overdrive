#pragma once

#include "Camera.hpp"

#include "../../Types/Vector3D.hpp"
#include <cstdint>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/mat4x4.hpp>

namespace NM{
    constexpr float zBufferDistance { 500.0f };
    struct miCamera : public Camera{
        void initValues( Vector3D up, int projection, float fovy ) override;
        void begin_3D( NeverMind const& renderer ) override;
        void end_3D() override;
        void setPosition( Vector3D position ) override;
        void setTarget( Vector3D target ) override;
        void setUp( Vector3D up ) override;
        void setFovy( float fovy ) override;
        void setDistanceRendering( DistanceRendering distance ) override;

        private:
        void setProyection( float zDistance = 300.f );
        float getEnumToFLoat( DistanceRendering distance ) override;
        const float DistanceOfRendering[ 4 ] { 100.f, 300.f, 500.f, 1000.f };

        Vector3D up_ { 0.f, 0.f, 0.f }, 
                 position_ { 0.f, 0.f, 0.f }, 
                 target_ { 0.f, 0.f, 0.f };

        glm::mat4 projection_ { 0 };
        float fovy_ { 0.f };

        glm::mat4 view { 0 };
        uint32_t renderWidth_{ 800 };
        uint32_t renderHeight_{ 600 };
    };
}
