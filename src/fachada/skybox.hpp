#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include <GL/glew.h>
#include <GL/glext.h>
#include <GLFW/glfw3.h>
#include <glm/mat4x4.hpp>

#include "shaders/CShader.hpp"
#include "shaders/shaderProgram.hpp"

namespace NM {
    struct Skybox {
        Skybox() = delete;

        Skybox(const std::string& skyBoxPath, const char* shaderVs, const char* shaderFs);

        operator bool() const;

        void loadCubeMesh();

        void drawSky(const glm::mat4& view, const glm::mat4& projection);

    private:
        void loadSkyboxShader( const char* shaderVs, const char* shaderFs );
        void loadSkyboxTexture();
        void setUp(int faceIndex, const unsigned char* cara );
        std::unique_ptr<unsigned char[]> extractFace(
            const unsigned char* src,
            int srcWidth,
            int srcHeight,
            int channels,
            int x,
            int y,
            int faceWidth,
            int faceHeight);

        uint32_t width_{0}, height_{0};
        uint32_t eachFaceWidth_{0}, eachFaceHeight_{0};
        GLuint id_{0};
        const std::string skyboxPath_{};
        int color_{0};

        // Datos para generar el cubo
        GLuint VAO{ 0 },VBO{ 0 };

        CShader vertexShader_{};
        CShader fragmentShader_{};
        CShaderProgram shaderProgram_{};
    };
}
