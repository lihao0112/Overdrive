#pragma once

#include "../resource_Type.hpp"
#include "../../../../../../../Types/Vector3D.hpp"
#include "../../../../../../shaders/shaderProgram.hpp"

#include "../Texture/TextureResource.hpp"

#include <GL/glew.h>
#include <memory>
#include <random>

namespace NM {
    //struct Texture;

    struct Material : public Resource_Type { 
        Material() = delete;
        Material( 
            const Vector3D& difuseColor, 
            const Vector3D& specularColor, 
            const Vector3D& ambientalColor, 
            const float& shininess, 
            Texture* texture ) 
            :
            diffuseColor_{ difuseColor }, 
            specularColor_{ specularColor }, 
            ambientColor_{ ambientalColor },
            shininess_{ shininess },
            texture_{ texture } {
                
                if ( diffuseColor_ == 0 && specularColor_ == 0 && ambientColor_ == 0 && shininess_ == 250 ) { 
                    setRandomColor();
                }
            }

        Material( 
            const Vector3D& difuseColor, 
            const Vector3D& specularColor, 
            const Vector3D& ambientalColor, 
            const float& shininess ) 
            :
            diffuseColor_{ difuseColor }, 
            specularColor_{ specularColor }, 
            ambientColor_{ ambientalColor },
            shininess_{ shininess },
            texture_{ nullptr } {
                if ( diffuseColor_ == 0 && specularColor_ == 0 && ambientColor_ == 0 && shininess_ == 250 ) { 
                    setRandomColor();
                }
            }

        Vector3D getDiffuse() const  { return diffuseColor_; }
        Vector3D getSpecular() const  { return specularColor_; }
        Vector3D getAmbient() const  { return ambientColor_; }
        float getShininess() const  { return shininess_; }

        const Texture* getTexture() const { return texture_; }

        void apply( CShaderProgram& shaderProgram ) const {
            shaderProgram.useProgram();

            shaderProgram.setFloat( "materialShininess", shininess_ );
            shaderProgram.setVec3( "materialAmbient", ambientColor_);
            shaderProgram.setVec3( "materialSpecular", specularColor_);
            shaderProgram.setVec3( "materialDiffuse", diffuseColor_);
            
            glActiveTexture( GL_TEXTURE0 );
            if ( texture_ && texture_->isLoaded() ) {
                
                glBindTexture( GL_TEXTURE_2D, texture_->getID() );
                shaderProgram.setInt( "texture_diffuse", 0 );
                shaderProgram.setInt( "hasTexture", 1 );
            } else {
                glBindTexture( GL_TEXTURE_2D, 0 );
                shaderProgram.setInt( "hasTexture", 0 );
            }
        }
        
        private:
        void setRandomColor() {
            // Generador de números aleatorios estático para que sea eficiente
            static std::random_device rd;
            static std::mt19937 gen(rd());
            static std::uniform_real_distribution<float> dis(0.0f, 1.0f);

            // Genera valores aleatorios para los canales RGB
            diffuseColor_  = Vector3D{ dis(gen), dis(gen), dis(gen) };
            specularColor_ = Vector3D{ dis(gen), dis(gen), dis(gen) };
            ambientColor_  = Vector3D{ dis(gen), dis(gen), dis(gen) };

            // Opcional: ajustar el shininess a un valor razonable para estos colores
            shininess_ = 32.0f;
        }

        Vector3D diffuseColor_, 
                 specularColor_, 
                 ambientColor_;

        float shininess_;
        Texture* texture_;
    };
}
