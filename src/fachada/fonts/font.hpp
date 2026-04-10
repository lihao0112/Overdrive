#pragma once

#include "../color.hpp"
#include "../shaders/shaderProgram.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <map>
#include <string>

namespace NM {

struct Character {
    unsigned int TextureID;
    int SizeX;
    int SizeY;
    int BearingX;
    int BearingY;
    unsigned int Advance;
};

class font {
public:
    bool loadFont(const char* fontPath, int fontSize); // cargar fuente
        CShaderProgram spMain;
    void Print(const char* text, int posX, int posY, int fontSize, Color color, uint32_t screenWidth, uint32_t screenHeight, CShaderProgram& spMain);

    std::map<char, Character> Characters_; // público para uso en miRender

private:
    unsigned int VAO, VBO;
};

}