#pragma once

#include "../TAGEntity.hpp"

struct TMalla {

};

namespace TAG {
    struct Mesh : public Entity {
        void dibujar ( glm::mat4 );
        Mesh ( /*TFichero*/ ) : malla( 3 /* TFichero */ ) {}

        private:
        int malla;

    };
}