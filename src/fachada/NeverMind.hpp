#pragma once

#include <cstddef>
#include <cstdint>
#include "../Types/Vector3D.hpp"
#include <glm/mat4x4.hpp>

struct GLFWwindow;
#include "estructures/models/render.hpp"
namespace NM{
    struct CShaderProgram;
    struct NeverMind{
        NeverMind() = default;
        
        virtual void RenderModel(const Modelo& model, Vector3D position, Vector3D axis_of_rotation, float rotation, Vector3D scale, std::size_t color) = 0;
        virtual void start_draw() = 0;
        virtual void end_draw() = 0;
        virtual void DrawSphere(Vector3D position, float radius, int color) = 0;
        virtual void DrawSphereWires(Vector3D position, float radius, int rings, int slices, int color) = 0;
        virtual void DrawLine3D(Vector3D position, Vector3D waypoint_Position) = 0;
        
        // Funciones para HUD
        virtual void DrawTextHUD(const char* text, int posX, int posY, int fontSize, int color) = 0;
        virtual int MeasureTextHUD(const char* text, int fontSize) = 0;
        virtual void DrawRectangleHUD(int posX, int posY, int width, int height, int color) = 0;
        virtual void DrawRectangleLinesHUD(int posX, int posY, int width, int height, int color) = 0;
        virtual void DrawTextureHUD(const char* imagePath, int posX, int posY, int width, int height) = 0;
        virtual int MeasureText(std::string text, int fontSize) = 0;

        virtual void DrawTriangle( Vector3D& vertice1, Vector3D& vertice2, Vector3D& vertice3, uint32_t color ) = 0;

        virtual bool ShouldWindowClose() = 0;
        virtual void terminateWindow() = 0;

        // Skybox
        virtual void LoadSkybox(const char* shaderVs, const char* shaderFs, const char* skyboxImagePath) = 0;
        virtual void DrawSkybox() = 0;
        virtual void UnloadSkybox() = 0;
        
        //si agrego el destructor, me preguntare que hare con los constructores de copia
        NeverMind& operator=(NeverMind const&) = delete;
        NeverMind& operator=(NeverMind&&) = delete;
        NeverMind(NeverMind const&) = delete;
        NeverMind(NeverMind&&) = delete;
        /*
        ~Render();//necesito poder destruirla
        */
        // virtual void clean_Up() = 0;

        virtual ~NeverMind() = default;
        virtual void CloseWindow() = 0;
        virtual void SetTargetFPS(int fps) = 0;
        virtual int GetFPS() = 0;

        virtual uint32_t getWidth() const = 0;
        virtual uint32_t getHeight() const = 0;
        virtual GLFWwindow* getWindow() const = 0;
        virtual void setFullScreen() = 0;
        virtual void setWindowedScreen( uint32_t w, uint32_t h ) = 0;
        virtual CShaderProgram const* getModelsShader() const = 0;
        virtual void setCameraMatrices(const glm::mat4& view, const glm::mat4& projection) const = 0;

    };
}
