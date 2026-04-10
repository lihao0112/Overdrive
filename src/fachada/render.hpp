#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <string>
#include "estructures/models/render.hpp"
#include "../Types/Vector3D.hpp"
#include "NeverMind.hpp"
#include <glm/mat4x4.hpp>
#include <raylib.h>

namespace NM{
    struct CShaderProgram;
    struct Render : public NeverMind{
        Render() = default;
        Render(char const* window_title, uint32_t w, uint32_t h, bool fullScreen = false);
        //static Model LoadModelo( char const* model );
        void RenderModel(const Modelo& model, Vector3D position, Vector3D axis_of_rotation, float rotation, Vector3D scale, size_t color) override;
        void start_draw() override;
        void end_draw() override;
        void DrawSphere(Vector3D position, float radius, int color) override;
        void DrawSphereWires(Vector3D position, float radius, int rings, int slices, int color) override;
        void DrawLine3D(Vector3D position, Vector3D waypoint_Position) override;
        int MeasureText(std::string text, int fontSize) override;
        
        // Funciones para HUD
        void DrawTextHUD(const char* text, int posX, int posY, int fontSize, int color) override;
        int MeasureTextHUD(const char* text, int fontSize) override;
        void DrawRectangleHUD(int posX, int posY, int width, int height, int color) override;
        void DrawRectangleLinesHUD(int posX, int posY, int width, int height, int color) override;
        void DrawTextureHUD(const char* imagePath, int posX, int posY, int width, int height) override;

        void DrawTriangle( Vector3D& vertice1, Vector3D& vertice2, Vector3D& vertice3, uint32_t color ) override;

        bool ShouldWindowClose() override;

        // Skybox
        void LoadSkybox(const char* shaderVs, const char* shaderFs, const char* skyboxImagePath) override;
        void DrawSkybox() override;
        void UnloadSkybox() override;

        void terminateWindow() override { return; }
        
        //si agrego el destructor, me preguntare que hare con los constructores de copia
        Render& operator=(Render const&) = delete;
        Render& operator=(Render&&) = delete;
        Render(Render const&) = delete;
        Render(Render&&) = delete;
        ~Render();
        void CloseWindow() override;
        void SetTargetFPS(int fps) override;
        int GetFPS() override;
        
        uint32_t getWidth() const override { return w_; }
        uint32_t getHeight() const override { return h_; }
        GLFWwindow* getWindow() const override { return nullptr; }
        CShaderProgram const* getModelsShader() const override { return nullptr; }
        void setCameraMatrices(const glm::mat4& view, const glm::mat4& projection) const override
        {
            static_cast<void>(view);
            static_cast<void>(projection);
        }
        // void clean_Up() override;
        void setFullScreen() override;
        void setWindowedScreen( uint32_t w, uint32_t h ) override;


        private:
        Color coloredInt(int color);
        const char* window_title_;
        uint32_t w_{800}, h_{600};
        bool fullScreen_{ false };

        bool skyboxLoaded_;
        Shader skyboxShader_;
        Model skyboxModel_;
        Texture2D skyboxTexture_;

        // Texture cache for HUD elements
        std::unordered_map<std::string, Texture2D> textureCache_;
        Texture2D loadCachedTexture(const char* imagePath);
        void unloadCachedTextures();
    };
}
