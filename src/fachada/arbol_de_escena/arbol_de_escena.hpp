#pragma once

#include <memory>
#define GLM_ENABLE_EXPERIMENTAL

#include <glm/glm.hpp>


#include "../../Types/Vector3D.hpp"
#include <vector>
#include <memory>
#include <cstddef>


namespace NM {

    struct Modelo;
    struct miRender;

    struct Node {
        Node( NM::Modelo* modelo );

        // Necesito una funcion para recorrer el arbol
        void update_Son_Matrix();

        // Otros 2 tanto para agregar como eliminar a un hijo

        bool addSon( std::unique_ptr< Node >& son );
        // Deberia de eliminar tambien los nodos hijo de dicho nodo
        bool removeSon ( Node* Son ); // Modificar para eliminar al hijo y a sus nietos

        // Un Getter para mostrar quien es el padre
        Node* getFather() const;

        // Getter para mostrar al hijo mediante una id y otra que devuelva a todos los hijos
        //Node* getSon( const int id );
        //std::vector<Node*> getAllSons ( const int& id_Father );
        
        // Transformaciones de Matrices
        void setTraslation( const Vector3D& Traslation );
        void setRotation( const Vector3D& Rotation );
        void setScale( const Vector3D& Scale );

        // Transformaciones con valores relativos
        void Relative_Traslation( const Vector3D& Traslation );
        void Relative_Rotation( const Vector3D& Rotation );
        void Relative_Scale( const Vector3D& Scale );

        // Getters para las transformaciones
        const Vector3D& getTraslation() const;
        const Vector3D& getRotation() const;
        const Vector3D& getScale() const;

        // Setter y Getter de la matriz
        const glm::mat4& get_Local_Transformation_Matrix() const;
        const glm::mat4& get_Global_Transformation_Matrix() const;
        void set_Local_Transformation_Matrix( const glm::mat4& Local_Matrix );
        NM::Modelo* getModel() const;
        void render( NM::miRender& renderer, std::size_t color = 0 );
        void renderTree( NM::miRender& renderer, std::size_t color = 0 );

        // Preguntar
        //void se// habria que cambiar la clase que es por la correctat_Transformation_Matrix( const glm::mat4& Local_Matrix );

        

        private :
        Node* father_;
        std::vector< std::unique_ptr< Node > > Sons_;
        // std::vector< std::unique_ptr< Node > > Sons_;
        NM::Modelo* modelo_;

        Vector3D translation_;
        Vector3D rotation_;
        Vector3D scale_;
        glm::mat4 transformMatrixLocal_,transformMatrixGlobal_; // Matriz compuesta por los vectores de :
        bool useLocalMatrix_{ false };
    };                                                                    // translation 
}                                                                         // rotation
                                                                          // scale
