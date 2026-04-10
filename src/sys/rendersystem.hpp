#pragma once
#include <cstdint>
#include <memory>

#include "../fachada/factory/factoria.hpp"

struct EntityManager;
struct Entity;
struct ComponentGroup;

namespace NM
{
    struct Render;
    struct NeverMind;
    struct miRender;
} // namespace NM

namespace SYS
{
    struct RenderSystem
    {
        explicit RenderSystem(char const *window_title, uint32_t const w, uint32_t const h);

        RenderSystem &operator=(RenderSystem const &) = delete;
        RenderSystem &operator=(RenderSystem &&) = delete;
        RenderSystem(RenderSystem const &) = delete;
        RenderSystem(RenderSystem &&) = delete;

        ~RenderSystem();

        void update(EntityManager &entityManager);
        bool windowNotClosed();
        void start_draw();
        void end_draw();

        // Métodos para acceso a la fachada de renderizado
        void DrawTextHUD(const char *text, int posX, int posY, int fontSize, int color);
        int MeasureTextHUD(const char *text, int fontSize);
        void DrawRectangleHUD(int posX, int posY, int width, int height, int color);
        void DrawRectangleLinesHUD(int posX, int posY, int width, int height, int color);
        void DrawTextureHUD(const char *imagePath, int posX, int posY, int width, int height);

        void SetTargetFPS(int fps);
        int MeasureText(std::string text, int fontSize);

        // Método para obtener el renderizador para sistemas que lo necesiten
        NM::NeverMind *getRender() { return realRender.get(); }

        // Skybox
        void LoadSkybox(const char *shaderVs, const char *shaderFs, const char *skyboxImagePath);
        void DrawSkybox();
        void UnloadSkybox();

        void killWindow();

        void debugDraw(EntityManager &entityManager, ComponentGroup &waypointsList);
        void debugVista(EntityManager &entityManager);

        uint32_t getWidth() { return realRender->getWidth(); }
        uint32_t getHeight() { return realRender->getHeight(); }

        uint32_t getReferenceWidth() { return 1280; }
        uint32_t getReferenceHeight() { return 720; }

        float getScale() { return static_cast<float>(getWidth()) / getReferenceWidth(); }

        void setFullScreen() { realRender->setFullScreen(); }
        void setWindowedScreen(uint32_t w, uint32_t h) { realRender->setWindowedScreen(w, h); }

      private:
        std::unique_ptr<NM::NeverMind> realRender;
    };
} // namespace SYS
