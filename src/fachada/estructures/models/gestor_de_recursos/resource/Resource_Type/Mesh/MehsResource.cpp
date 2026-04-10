#include "MehsResource.hpp"

#include <GL/glew.h>
#include <GL/glext.h>
#include <GLFW/glfw3.h>
#include <cstddef>

namespace NM {
    Mesh::Mesh( const std::vector< vertex >& vertices, const std::vector< unsigned int >& Indexes) : 
    Vertices_{ vertices }, Index_{ Indexes } {

        setUp();

    }
    void Mesh::draw() {
        // Vincular el VAO de esta mesh
        glBindVertexArray(VAO);

        // Dibujar usando los índices
        glDrawElements(
            GL_TRIANGLES,               // Dibujar triángulos
            static_cast<GLsizei>(Index_.size()), // Número de índices
            GL_UNSIGNED_INT,            // Tipo de los índices
            nullptr                     // Offset en EBO
        );

        // Desvincular VAO por seguridad
        glBindVertexArray(0);
    }

    void Mesh::setUp(){
        // Generar los buffers
        glGenVertexArrays   ( 1, &VAO );
        glGenBuffers        ( 1, &VBO );
        glGenBuffers        ( 1, &EBO );

        // Asignar los buffers
        glBindVertexArray   ( VAO );
        glBindBuffer        ( GL_ARRAY_BUFFER ,VBO);
        glBindBuffer        ( GL_ELEMENT_ARRAY_BUFFER, EBO);

        // Subir los vertices a la GPU
        glBufferData        ( GL_ARRAY_BUFFER,
                              Vertices_.size() * sizeof( vertex ) , 
                              Vertices_.data(),
                             GL_STATIC_DRAW); // GL_STATIC_DRAW manda los datos a la memoria rapida de la GPU, 
                                                    // porque va a ser inicializado una vez, pero utilizada multiples veces

        // Subir los indices a la GPU
        glBufferData        ( GL_ELEMENT_ARRAY_BUFFER,
                              Index_.size() * sizeof( unsigned int ) , 
                              Index_.data(),
                             GL_STATIC_DRAW);

        
        
        // Atributos de los vertices
        // posición de los vertices
        glVertexAttribPointer( 
                        0, 3, 
                        GL_FLOAT, 
                        GL_FALSE, 
                        sizeof(vertex), 
                        reinterpret_cast<void*>( offsetof( vertex, position_ ) ));

        glEnableVertexAttribArray(0);

        // normales
        glVertexAttribPointer(
                        1, 3, 
                        GL_FLOAT, 
                        GL_FALSE, 
                        sizeof(vertex), 
                        reinterpret_cast<void*>( offsetof( vertex, normal_ ) ));
                        // Preguntar si el uso de reinterpret cast esta bien utilizado aqui

        glEnableVertexAttribArray(1);

        // texCoords
        // Preguntar al profe, no se si deberia estar aqui esto
        glVertexAttribPointer(
                        2, 2, 
                        GL_FLOAT, 
                        GL_FALSE, 
                        sizeof(vertex), 
                        reinterpret_cast<void*>( offsetof( vertex, texture_Coords_ ) ));
        
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
        
    }
}
