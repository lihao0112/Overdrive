#pragma once

#include "Camera.hpp"

#include <raylib.h>

#include "../../Types/Vector3D.hpp"

namespace NM{

    struct raylibCamera : public Camera{
        void initValues( Vector3D up, int projection, float fovy ) override;
        void begin_3D( NeverMind const& renderer ) override;
        void end_3D() override;
        void setPosition( Vector3D position ) override;
        void setTarget( Vector3D target ) override;
        void setUp( Vector3D up ) override;
        void setFovy( float fovy ) override;
        void setDistanceRendering( DistanceRendering distance ) override{}


        private:
        float getEnumToFLoat( DistanceRendering distance ) override{ static_cast<void>( distance ); return 0; }

        ::Camera camara_;// raylib camera
    };
}
