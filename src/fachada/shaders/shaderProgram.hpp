#pragma once
#include "CShader.hpp"

#include "../../Types/Vector3D.hpp"

#include <GL/gl.h>
#include <GL/glew.h>
#include <GL/glext.h>
#include <print>
#include <string>
#include <vector>

namespace NM {
    struct CShaderProgram{
        static constexpr int LOCATION_NOT_FOUND { -1 };
        void createProgram() { uiProgram = glCreateProgram(); }
        
        void deleteProgram() {
            glDeleteProgram( uiProgram );
            uiProgram = 0;
            bLinked = false;
        }

        bool addShaderToProgram(CShader* shShader) {
            if ( shShader->isLoaded() == false ) return false;
            glAttachShader( uiProgram, shShader->getShaderID() );
            return true;
        }
        bool linkProgram() {
            int isLinked;
            glLinkProgram( uiProgram );
            glGetProgramiv(  uiProgram, GL_LINK_STATUS, &isLinked );

            if (isLinked == GL_FALSE) {
                int len;
                glGetProgramiv(uiProgram, GL_INFO_LOG_LENGTH, &len);
                std::vector< char > log(len);
                glGetProgramInfoLog(uiProgram, len, &len, log.data());
                std::print("Error al enlazar el programa del shader:\n{}\n", log.data());
                return bLinked = false;
            }

            return bLinked = true;
        }

        void useProgram() const { 
            if ( bLinked ) {
                glUseProgram( uiProgram );
                return;
            } else std::print( "Error, se intento utilizar un programa no linkeado.\n" );
        }

        const GLuint getProgramID() const { return uiProgram;}

        void setVec3( const std::string& name, const Vector3D& value ) const { 
            GLuint location = glGetUniformLocation ( uiProgram, name.c_str() );
            if ( location != LOCATION_NOT_FOUND ) glUniform3f( location, value.x_, value.y_, value.z_ );
        }

        void setFloat( const std::string& name, const float& value ) const {
            
            GLuint location = glGetUniformLocation( uiProgram, name.c_str() );
            if ( location != LOCATION_NOT_FOUND ) glUniform1f( location, value );
        
        }

        void setInt( const std::string& name, const int& value ) const {

            GLuint location = glGetUniformLocation( uiProgram, name.c_str() );
            if ( location != LOCATION_NOT_FOUND ) glUniform1i( location, value );
            
        }

        void setMat4( const std::string& name, const float* value, bool transpose = false ) const {
            GLuint location = glGetUniformLocation( uiProgram, name.c_str() );
            if ( location != LOCATION_NOT_FOUND ) {
                glUniformMatrix4fv( location, 1, transpose ? GL_TRUE : GL_FALSE, value );
            }
        }

        CShaderProgram() : uiProgram{ 0 }, bLinked{ false } {} 

        GLuint getViewLoc() const {
            GLuint location = glGetUniformLocation( uiProgram, "view" );
            return location;
        }

        GLuint getProjectionLoc() const {
            GLuint location = glGetUniformLocation( uiProgram, "projection" );
            return location;
        }

    private:
        GLuint uiProgram { 0 };
        bool bLinked { false };
    };
}
