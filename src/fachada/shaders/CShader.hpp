#pragma once

#include <cstdint>
#include <string>

#include <GL/glew.h>
#include <GL/gl.h>

namespace NM {
    struct CShader{
            
        CShader();

        bool loadShader(const std::string& file, int type);
        void deleteShader();

        bool isLoaded() const;
        GLuint getShaderID() const;

        ~CShader();

        private:
            GLuint uiShader;
            int iType_;
            bool bLoaded;
    };
}