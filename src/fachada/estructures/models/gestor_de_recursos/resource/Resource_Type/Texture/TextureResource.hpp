#pragma once

#include "../resource_Type.hpp"
#include <cstddef>
#include <cstdint>

#include <GL/glew.h>
#include <GL/glext.h>
#include <GLFW/glfw3.h>
#include <string>

namespace NM {
    struct Texture : public Resource_Type {

        Texture( const std::string& texturePath );
        Texture();
        
        ~Texture();

        const std::string& getTexturePath() const;
        const std::string& getFullTexturePath() const;
        const GLuint getID() const;
        bool isLoaded() const;
        operator bool() const;
        void bind( uint32_t ) const;

        private:

        void loadTexture( const std::string& texturepath, unsigned char*& datos );

        void setUp( unsigned char* const& datos );
        

        std::string texturePath_{ "" }, fullTexturePath_{ "" };
        GLuint id_ { 0 };
        uint32_t width_ { 0 }, height_ { 0 };
        int color_ { 0 };
    };
}
