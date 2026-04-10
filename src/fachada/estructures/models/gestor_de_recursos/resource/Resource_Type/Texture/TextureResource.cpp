#include "TextureResource.hpp"
#define STB_IMAGE_IMPLEMENTATION

#include <stb/stb_image.h>
#include <iostream>
#include <memory>
#include <filesystem>
#include <print>


namespace NM {
    Texture::Texture( const std::string& texturePath ) {
        if ( texturePath == "") return;
        unsigned char* datos;
        loadTexture( texturePath, datos );
        setUp( datos );
        if ( id_ == 0 ) {
            std::print( "No se pudo cargar la textura:{}\n", texturePath );
            return;
        }
        
        stbi_image_free( const_cast< unsigned char* >( datos ) );
    }
    
    Texture::Texture() {}

    void Texture::setUp( unsigned char* const& datos ) {
        glGenTextures(1, &id_);
        glBindTexture(GL_TEXTURE_2D, id_);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        GLenum format = (color_ == 4) ? GL_RGBA : GL_RGB;

        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            format,
            width_,
            height_,
            0,
            format,
            GL_UNSIGNED_BYTE,
            datos
        );

        glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    
    
    void Texture::bind(uint32_t slot = 0) const {
        glActiveTexture(GL_TEXTURE0 + slot);
        glBindTexture(GL_TEXTURE_2D, id_);
    }
    
    Texture::~Texture() {
        if (id_ != 0) glDeleteTextures(1, &id_);
    }

    const std::string& Texture::getTexturePath() const {
        return texturePath_;
    }

    const std::string& Texture::getFullTexturePath() const {
        return fullTexturePath_;
    }

    Texture::operator bool() const { return id_ != 0;}

    const GLuint Texture::getID() const { return id_; }
    bool Texture::isLoaded() const { return id_ != 0; }

    void Texture::loadTexture( const std::string& texturepath, unsigned char*& datos ) {
            
        int width, height, color;
        datos = stbi_load(texturepath.c_str(), &width, &height, &color, 0);
        if ( datos ) {
            width_ = width;
            height_ = height;
            color_ = color;
            texturePath_ = texturepath;
            fullTexturePath_ = std::filesystem::path(texturepath).lexically_normal().string();

        } 
    }

}
