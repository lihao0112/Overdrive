#pragma once


#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <vector>

#include "../resource_Type.hpp"
#include "../../Vertex/vertex.hpp"

namespace NM {
    struct Mesh : public Resource_Type {
        Mesh() = delete;
        Mesh( const std::vector< vertex >& vertices, const std::vector< unsigned int >& Indexes);

        void draw();
        const std::vector<vertex>& getVertices() const { return Vertices_; }

        private:
        // Es una estructura de datos con, 
        // la posicion del vertice, coordenada de la textura y normales
        std::vector<vertex> Vertices_;
        std::vector<unsigned int> Index_;

        // Buffers
        unsigned int 
        EBO, // Indices de la malla, como se forman los poligonos
        VBO, // Datos de los vertices
        VAO; // Interpretacion de como debe de interpretarse EBO y VBO

        void setUp();
        

    };
}