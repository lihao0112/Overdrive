#include "miCamera.hpp"

#include <GL/glew.h>
#include <cstdint>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/gtc/type_ptr.hpp> 

#include "../miRender.hpp"

namespace NM{
    void miCamera::initValues( Vector3D up, int projection, float fovy) {
        up_ = up; fovy_ = fovy; setProyection();
    }

    void miCamera::begin_3D( NeverMind const& renderer ){
        renderWidth_ = renderer.getWidth();
        renderHeight_ = renderer.getHeight();
        setProyection();

        auto const* modelsShader = renderer.getModelsShader();
        if ( !modelsShader ) {
            return;
        }
        const auto& modelsShaderRef = *modelsShader;
        modelsShaderRef.useProgram();
        
        view = glm::lookAt(
            glm::vec3(position_.x_, position_.y_, position_.z_),
            glm::vec3(target_.x_, target_.y_, target_.z_),
            glm::vec3(up_.x_, up_.y_, up_.z_)
        );

        GLuint proLoc = modelsShaderRef.getProjectionLoc();
        GLuint viewLoc = modelsShaderRef.getViewLoc();

        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(proLoc, 1, GL_FALSE, glm::value_ptr(projection_));
        renderer.setCameraMatrices(view, projection_);
    }
    void miCamera::end_3D(){ }
    void miCamera::setPosition( Vector3D position ){ position_ = position; }
    void miCamera::setTarget( Vector3D target ){ target_ = target; }
    void miCamera::setUp( Vector3D up ){ up_ = up; }
    void miCamera::setFovy( float fovy ){ fovy_ = fovy; setProyection(); }
    
    void miCamera::setDistanceRendering( DistanceRendering distance ) {
        setProyection( getEnumToFLoat( distance ) );
    }


    void miCamera::setProyection( float zDistance ) { 
        const float width = ( renderWidth_ > 0 ) ? static_cast< float >( renderWidth_ ) : 1.0f;
        const float height = ( renderHeight_ > 0 ) ? static_cast< float >( renderHeight_ ) : 1.0f;
        projection_ = glm::perspective (glm::radians(fovy_), width / height , 0.1f, zDistance);  
    }
    
    float miCamera::getEnumToFLoat( DistanceRendering distance ) {
        switch ( distance ) {
            case DistanceRendering::near:       return DistanceOfRendering[ 0 ];
            case DistanceRendering::medium:     return DistanceOfRendering[ 1 ];
            case DistanceRendering::far:        return DistanceOfRendering[ 2 ];
            case DistanceRendering::extra_far:  return DistanceOfRendering[ 3 ];
        }
    }
}
