#pragma once

#include "../../Types/Vector3D.hpp"

namespace NM{
    struct NeverMind;
}

namespace NM{
    struct Camera{
        enum class DistanceRendering{ near, medium, far, extra_far};

        virtual void initValues( Vector3D up, int projection, float fovy ) = 0;
        virtual void begin_3D( NeverMind const& renderer ) = 0;
        virtual void end_3D() = 0;
        virtual void setPosition( Vector3D position ) = 0;
        virtual void setTarget( Vector3D target ) = 0;
        virtual void setUp( Vector3D up ) = 0;
        virtual void setFovy( float fovy ) = 0;
        virtual void setDistanceRendering( DistanceRendering distance ) = 0;
        
        private:
        virtual float getEnumToFLoat( DistanceRendering distance ) = 0;


    };
}
