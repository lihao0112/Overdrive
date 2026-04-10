#include "arbol_de_escena.hpp"

#include <algorithm>
#include <memory>
#include <vector>


#include <glm/gtc/matrix_transform.hpp>   // translate, scale, rotate
#include <glm/gtx/euler_angles.hpp>       // yawPitchRoll

#include "../estructures/models/render.hpp"
#include "../miRender.hpp"


namespace NM {
    Node::Node(  NM::Modelo* modelo ) : 
            father_{ nullptr },
            modelo_{ modelo },
            translation_{0,0,0},
            rotation_{0,0,0},
            scale_{1,1,1},
            transformMatrixLocal_{ },
            transformMatrixGlobal_{ } { }

    void Node::update_Son_Matrix() {
        if (!useLocalMatrix_) {
            transformMatrixLocal_ = glm::translate ( glm::mat4{ 1.f }, glm::vec3{ translation_.x_, translation_.y_, translation_.z_, }) *
                                    glm::yawPitchRoll ( glm::radians(rotation_.y_), glm::radians(rotation_.x_), glm::radians(rotation_.z_) ) *
                                    glm::scale(glm::mat4{ 1.f }, glm::vec3{ scale_.x_, scale_.y_, scale_.z_});
        }

        transformMatrixGlobal_ = father_ ? // La matriz global es para el mundo 3d
                                 father_->transformMatrixGlobal_ * transformMatrixLocal_ :
                                 transformMatrixLocal_;
        
        if ( Sons_.empty() ) return;

        for ( auto& child : Sons_ ) {
            child->update_Son_Matrix();
        }
                           
    }

    bool Node::addSon ( std::unique_ptr< Node >& son ) {
        // Deberia de agregar el hijo en el arbol de escena,
        // es decir, agregarlo al vector de hijos

        // El problema es que, no se si deberia de pasarle el padre
        if ( !son || son->father_ != nullptr ) return false;
        
        son->father_ = this;
        this -> Sons_.emplace_back( std::move( son ) ); // Utilizo move para asegurarme de que el puntero es movido, es decir, destruido
        return true; // Para indicar que se agrego de manera exitosa
        
    }

    // Primera version del remove
    bool Node::removeSon ( Node* Son ) {
        // Primero, deberia de comprobar que
        // el nodo hijo pasado no sea nullpointer
        // y tambien que tenga padre

        if ( !Son || Son->father_ == nullptr ) return false;

        // No se si deberia de marcarlo como inhabilitado o eliminarlo directamente

        auto& father = *Son->father_; // Le pongo otro nombre, referencia

        // std::find devuelve un iterador
        auto it = std::find_if ( father.Sons_.begin(), 
                                  father.Sons_.end(), 
                                  [ &Son ] ( std::unique_ptr< Node >& ptr ) {
                                        return ptr.get() == Son;
                                    });

        if ( it == father.Sons_.end() ) return false;
        
        it->get()->father_ = nullptr;
        father.Sons_.erase( it );

        return true;

    }


    // Setters, sin terminar, falta hacer que los hijos tambien hagan esta transformacion
    void Node::setTraslation( const Vector3D& Traslation ) {
        translation_ = Traslation;
        useLocalMatrix_ = false;

        update_Son_Matrix(); // Actualizo primero este nodo
                             // Luego los hijos, nietos, etc..
    }

    void Node::setRotation( const Vector3D& Rotation ) {
        rotation_ = Rotation;
        useLocalMatrix_ = false;

        update_Son_Matrix();
    }
    
    void Node::setScale( const Vector3D& Scale ) {
        scale_ = Scale;
        useLocalMatrix_ = false;

        update_Son_Matrix();
    }

    // Funciones relativas

    // No compruebo si tienen padre aqui, porque los huerfanos tambien deben de poder moverse
    void Node::Relative_Traslation( const Vector3D& Traslation ) {
        translation_ += Traslation;
        useLocalMatrix_ = false;
        update_Son_Matrix();
    }

    void Node::Relative_Rotation( const Vector3D& Rotation ) { 
        rotation_ += Rotation;
        useLocalMatrix_ = false;
        update_Son_Matrix();
    }

    void Node::Relative_Scale( const Vector3D& Scale ) {
        scale_ += Scale;
        useLocalMatrix_ = false;
        update_Son_Matrix();
    }
    
    void Node::set_Local_Transformation_Matrix( const glm::mat4& Local_Matrix ) {
        transformMatrixLocal_ = Local_Matrix;
        useLocalMatrix_ = true;
        update_Son_Matrix();
    }



    // Getters

    Node* Node::getFather () const { 
        return father_;
    }

    const Vector3D& Node::getTraslation() const {
        return translation_;
    }

    const Vector3D& Node::getRotation() const {
        return rotation_;
    }

    const Vector3D& Node::getScale() const { 
        return scale_;
    }

    const glm::mat4& Node::get_Local_Transformation_Matrix() const { 
        return transformMatrixLocal_;
    }

    const glm::mat4& Node::get_Global_Transformation_Matrix() const {
        return transformMatrixGlobal_;
    }

    NM::Modelo* Node::getModel() const {
        return modelo_;
    }

    void Node::render( NM::miRender& renderer, std::size_t color ) {
        if ( modelo_ ) {
            renderer.RenderModel( *modelo_, transformMatrixGlobal_, color );
        }

        for ( auto& child : Sons_ ) {
            child->render( renderer, color );
        }
    }

    void Node::renderTree( NM::miRender& renderer, std::size_t color ) {
        update_Son_Matrix();
        render( renderer, color );
    }
}
