#include "font.hpp"
#include <cstdint>
#include <iostream>
#include <fstream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace NM {

    bool font::loadFont(const char* fontPath, int fontSize)
    {
        FT_Library ft;
        if (FT_Init_FreeType(&ft)) {
            std::cerr << "Error: FreeType no pudo inicializarse\n";
            return false;
        }

        std::string path = std::string("Assets/font/") + fontPath;
        std::ifstream f(path);
        if (!f.good()) {
            std::cerr << "Error: fuente no encontrada: " << path << "\n";
            FT_Done_FreeType(ft);
            return false;
        }

        FT_Face face;
        if (FT_New_Face(ft, path.c_str(), 0, &face)) {
            std::cerr << "Error: no se pudo cargar la fuente: " << path << "\n";
            FT_Done_FreeType(ft);
            return false;
        }

        FT_Set_Pixel_Sizes(face, 0, fontSize);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        Characters_.clear();

        for (unsigned char c = 0; c < 128; c++)
        {
            if (FT_Load_Char(face, c, FT_LOAD_RENDER)) {
                std::cerr << "Error cargando glyph: " << c << "\n";
                continue;
            }

            GLuint texture;
            glGenTextures(1, &texture);
            glBindTexture(GL_TEXTURE_2D, texture);

            glTexImage2D(GL_TEXTURE_2D, 0, GL_RED,
                        face->glyph->bitmap.width, face->glyph->bitmap.rows,
                        0, GL_RED, GL_UNSIGNED_BYTE, face->glyph->bitmap.buffer);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

            Character character = {
                texture,
                face->glyph->bitmap.width,
                face->glyph->bitmap.rows,
                face->glyph->bitmap_left,
                face->glyph->bitmap_top,
                static_cast<unsigned int>(face->glyph->advance.x)
            };

            Characters_.insert(std::pair<char, Character>(c, character));
        }

        glBindTexture(GL_TEXTURE_2D, 0);
        FT_Done_Face(face);
        FT_Done_FreeType(ft);

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, nullptr, GL_DYNAMIC_DRAW);

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        return true;
    }

    void font::Print(const char* text, int posX, int posY, int fontSize, Color color,
                    uint32_t screenWidth, uint32_t screenHeight, CShaderProgram& spMain)
    {
        if (!text) return;

        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        spMain.useProgram();

        glUniform1i(glGetUniformLocation(spMain.getProgramID(), "text"), 0);
        glUniform1i(glGetUniformLocation(spMain.getProgramID(), "uMode"), 1);
        glUniform4f(glGetUniformLocation(spMain.getProgramID(), "textColor"),
                    color.r, color.g, color.b, color.a );

        glm::mat4 projection = glm::ortho(0.f, static_cast<float>(screenWidth),
                                        static_cast<float>(screenHeight), 0.f);
        glUniformMatrix4fv(glGetUniformLocation(spMain.getProgramID(), "projection"), 1, GL_FALSE, &projection[0][0]);

        glActiveTexture(GL_TEXTURE0);
        glBindVertexArray(VAO);

        float scale = fontSize / 48.0f;

        float baseline = posY + 48.0f * scale; 

        for (const char* c = text; *c != '\0'; ++c)
        {
            Character ch = Characters_[*c];

            float xpos = posX + ch.BearingX * scale;
            float ypos = baseline - ch.BearingY * scale;

            float w = ch.SizeX * scale;
            float h = ch.SizeY * scale;

            float vertices[6][4] = {
                { xpos,     ypos,       0.0f, 0.0f },
                { xpos,     ypos + h,   0.0f, 1.0f },
                { xpos + w, ypos + h,   1.0f, 1.0f },

                { xpos,     ypos,       0.0f, 0.0f },
                { xpos + w, ypos + h,   1.0f, 1.0f },
                { xpos + w, ypos,       1.0f, 0.0f }
            };

            glBindTexture(GL_TEXTURE_2D, ch.TextureID);
            glBindBuffer(GL_ARRAY_BUFFER, VBO);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

            glDrawArrays(GL_TRIANGLES, 0, 6);

            posX += (ch.Advance >> 6) * scale;
        }

        glBindVertexArray(0);
        glBindTexture(GL_TEXTURE_2D, 0);

        glUniform1i(glGetUniformLocation(spMain.getProgramID(), "uMode"), 0);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }
}
