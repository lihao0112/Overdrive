#pragma once

#include "estructures/models/gestor_de_recursos/resource/Resource_Type/Texture/TextureResource.hpp"
#include "estructures/models/gestor_de_recursos/resource_manager.hpp"
#include "fonts/font.hpp"
#include "shaders/CShader.hpp"
#include "shaders/shaderProgram.hpp"
#include "color.hpp"
#include "skybox.hpp"

#include "../Types/Vector3D.hpp"
#include "NeverMind.hpp"
#include "estructures/models/render.hpp"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <glm/mat4x4.hpp>
#include <memory>

namespace NM
{   
    struct miRender : public NeverMind
    {
        static constexpr int Number_of_VBO { 3 };
        static constexpr int Number_of_VAO { 2 };


        miRender() = default;
        miRender(char const *window_title, uint32_t w, uint32_t h, bool fullScreen = false);
        void RenderModel(const Modelo &model, Vector3D position, Vector3D axis_of_rotation, float rotation, Vector3D scale,
                         std::size_t color) override;
        void RenderModel(const Modelo &model, const glm::mat4& modelMatrix, std::size_t color = 0);
        void start_draw() override;
        void end_draw() override;
        void DrawSphere(Vector3D position, float radius, int color) override;
        void DrawSphereWires(Vector3D position, float radius, int rings, int slices, int color) override;
        void DrawLine3D(Vector3D position, Vector3D waypoint_Position) override;
        int MeasureText(std::string text, int fontSize);
        // Funciones para HUD
        void DrawTextHUD(const char *text, int posX, int posY, int fontSize, int color) override;
        int MeasureTextHUD(const char *text, int fontSize) override;
        void DrawRectangleHUD(int posX, int posY, int width, int height, int color) override;
        void DrawRectangleLinesHUD(int posX, int posY, int width, int height, int color) override;
        void DrawTextureHUD(const char *imagePath, int posX, int posY, int width, int height) override;

        void DrawTriangle(Vector3D &vertice1, Vector3D &vertice2, Vector3D &vertice3, uint32_t color) override;

        // Skybox
        void LoadSkybox(const char *shaderVs, const char *shaderFs, const char *skyboxImagePath) override;
        void DrawSkybox() override;
        void UnloadSkybox() override;

        // si agrego el destructor, me preguntare que hare con los constructores de copia
        miRender &operator=(miRender const &) = delete;
        miRender &operator=(miRender &&) = delete;
        miRender(miRender const &) = delete;
        miRender(miRender &&) = delete;

        bool ShouldWindowClose() override;
        void terminateWindow() override;

        void CloseWindow() override;
        void SetTargetFPS(int fps) override;
        int GetFPS() override;
        // void clean_Up() override;
        
        uint32_t getWidth() const override { return w_; }
        uint32_t getHeight() const override { return h_; }
          
        void setFullScreen() override;
        void setWindowedScreen( uint32_t w, uint32_t h ) override;

        GLFWwindow* getWindow() const override { return window_; }
        const CShaderProgram& getMainShader() const { return spMain; }
        CShaderProgram const* getModelsShader() const override { return &spModels; }
        void setCameraMatrices(const glm::mat4& view, const glm::mat4& projection) const override;
        
        
        

      private:
        std::array< float, 12 > spawnRectangle( int x, int y, int width, int height );

        template < typename T >
        void bindRectangleBuffersa( T* first, int size, int VBOType = 0 );
        
        void changeWindowMode();
        void genBuffers();
        void render( const GLenum mode, const int vertexNum);
        void setColor( const GLenum mode, const uint32_t VBO, const int vertexNum);
        Color coloredInt(int color);

        inline static GLFWwindow* window_ = nullptr;
        const char *window_title_;
        bool fullScreen_{ false };
        int windowPosX_, windowPosY_;
        uint32_t w_ , h_;

        NM::font myFont;
        uint32_t squareVBO_[ Number_of_VBO ];
        uint32_t triangleVBO_[ Number_of_VBO ];
        uint32_t VAO_[ Number_of_VAO ];
        
        CShader shVertex, shFragment;
        CShader shVertexModels, shFragmentModels;

        CShaderProgram spModels;
        CShaderProgram spMain;


        std::unique_ptr<Skybox> sky_{};

        inline static glm::mat4 currentView_{1.0f};
        inline static glm::mat4 currentProjection_{1.0f};
    };
} // namespace NM
