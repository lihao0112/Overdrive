#pragma once

#include "../TAGEntity.hpp"
#include "../../../../Types/Vector3D.hpp"

namespace TAG {
    struct Light:public Entity {
        Light() = default;

        void setIntensidad( float& intensidad ) { intensidad = intensidad_; }
        float getIntensidad(  ) { return intensidad_; }
        
        void setOrigin( Vector3D& new_Origin ) { origen_ = new_Origin; }
        Vector3D getOrigin() { return origen_; }

        void dibujar ( glm::mat4 );

        private:
        float intensidad_;
        Vector3D origen_; // Posicion de la luz
        
    };
}