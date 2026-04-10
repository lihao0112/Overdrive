#include "skybox.hpp"

#include <array>
#include <memory>

#include <glm/gtc/type_ptr.hpp>
#include <stb/stb_image.h>

namespace NM {
    Skybox::Skybox(const std::string& skyBoxPath, const char* shaderVs, const char* shaderFs) : skyboxPath_{skyBoxPath} {
        loadSkyboxShader( shaderVs, shaderFs );
        loadCubeMesh();
        loadSkyboxTexture();
    }

    void Skybox::loadSkyboxShader( const char* shaderVs, const char* shaderFs ) {
        if (!vertexShader_.loadShader(shaderVs, GL_VERTEX_SHADER)) {
            return;
        }

        if (!fragmentShader_.loadShader(shaderFs, GL_FRAGMENT_SHADER)) {
            vertexShader_.deleteShader();
            return;
        }

        shaderProgram_.createProgram();
        if (!shaderProgram_.addShaderToProgram(&vertexShader_) ||
            !shaderProgram_.addShaderToProgram(&fragmentShader_) ||
            !shaderProgram_.linkProgram()) {
            shaderProgram_.deleteProgram();
            vertexShader_.deleteShader();
            fragmentShader_.deleteShader();
            return;
        }

        shaderProgram_.useProgram();
        shaderProgram_.setInt("skybox", 0);
    }

    void Skybox::drawSky(const glm::mat4& view, const glm::mat4& projection) {
        glm::mat4 skyView = glm::mat4(glm::mat3(view));

        shaderProgram_.useProgram();
        shaderProgram_.setMat4("view", glm::value_ptr(skyView));
        shaderProgram_.setMat4("projection", glm::value_ptr(projection));

        glDepthFunc(GL_LEQUAL);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, id_);
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
        glDepthFunc(GL_LESS);
    }

    void Skybox::loadCubeMesh() {
        constexpr float cubeVertices[] = {
            -1.0f,  1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,

            -1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,

            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f,  1.0f,
            1.0f,  1.0f,  1.0f,
            1.0f,  1.0f,  1.0f,
            1.0f,  1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,

            -1.0f, -1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
            1.0f,  1.0f,  1.0f,
            1.0f,  1.0f,  1.0f,
            1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,

            -1.0f,  1.0f, -1.0f,
            1.0f,  1.0f, -1.0f,
            1.0f,  1.0f,  1.0f,
            1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f, -1.0f,

            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
            1.0f, -1.0f,  1.0f
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);
    }

    void Skybox::loadSkyboxTexture() {
        if (skyboxPath_.empty()) return;
        

        int width, height, color;
        unsigned char* datos = stbi_load(skyboxPath_.c_str(), &width, &height, &color, 0);
        if (!datos) return;
        

        // asignar los datos
        width_ = static_cast<uint32_t>(width);
        height_ = static_cast<uint32_t>(height);
        color_ = color;
        eachFaceWidth_ = width_ / 4;
        eachFaceHeight_ = height_ / 3;

        if (eachFaceWidth_ == 0 || eachFaceHeight_ == 0) {
            stbi_image_free(datos);
            return;
        }

        glGenTextures(1, &id_);
        glBindTexture(GL_TEXTURE_CUBE_MAP, id_);

        auto caras = std::array<std::unique_ptr<unsigned char[]>, 6>{
            extractFace(datos, width_, height_, color_, 2 * eachFaceWidth_, 1 * eachFaceHeight_, eachFaceWidth_, eachFaceHeight_), // RIGHT
            extractFace(datos, width_, height_, color_, 0 * eachFaceWidth_, 1 * eachFaceHeight_, eachFaceWidth_, eachFaceHeight_), // LEFT
            extractFace(datos, width_, height_, color_, 1 * eachFaceWidth_, 0 * eachFaceHeight_, eachFaceWidth_, eachFaceHeight_), // TOP
            extractFace(datos, width_, height_, color_, 1 * eachFaceWidth_, 2 * eachFaceHeight_, eachFaceWidth_, eachFaceHeight_), // BOTTOM
            extractFace(datos, width_, height_, color_, 1 * eachFaceWidth_, 1 * eachFaceHeight_, eachFaceWidth_, eachFaceHeight_), // FRONT
            extractFace(datos, width_, height_, color_, 3 * eachFaceWidth_, 1 * eachFaceHeight_, eachFaceWidth_, eachFaceHeight_)  // BACK
        };

        for (int i = 0; i < static_cast<int>(caras.size()); ++i) {
            if (!caras[i]) {
                glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
                glDeleteTextures(1, &id_);
                id_ = 0;
                stbi_image_free(datos);
                return;
            }

            setUp( i, caras[i].get() );
        }

        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
        stbi_image_free(datos);
    }

    std::unique_ptr<unsigned char[]> Skybox::extractFace(
        const unsigned char* src,
        int srcWidth, int srcHeight,
        int channels,
        int x, int y,
        int faceWidth, int faceHeight
        ) {
        if (!src || faceWidth <= 0 || faceHeight <= 0 || channels <= 0) {
            return {};
        }

        if (x < 0 || y < 0 || x + faceWidth > srcWidth || y + faceHeight > srcHeight) {
            return {};
        }

        auto face = std::make_unique<unsigned char[]>(faceWidth * faceHeight * channels);

        for (int row = 0; row < faceHeight; ++row) {
            for (int col = 0; col < faceWidth; ++col) {
                for (int c = 0; c < channels; ++c) {
                    int srcIndex = ((y + row) * srcWidth + (x + col)) * channels + c;
                    int dstIndex = (row * faceWidth + col) * channels + c;
                    face[dstIndex] = src[srcIndex];
                }
            }
        }

        return face;
    }

    void Skybox::setUp(int faceIndex, const unsigned char* cara) {
        GLenum format = (color_ == 4) ? GL_RGBA : GL_RGB;

        glTexImage2D(
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + faceIndex,
            0,
            format,
            eachFaceWidth_,
            eachFaceHeight_,
            0,
            format,
            GL_UNSIGNED_BYTE,
            cara
        );
    }

    Skybox::operator bool() const {
        return id_ != 0;
    }
}
