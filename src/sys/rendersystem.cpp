#include "rendersystem.hpp"

#include "../ECS/EntityManager.hpp"

namespace SYS
{
    RenderSystem::RenderSystem(char const *window_title, uint32_t const w, uint32_t const h)
        : realRender(NM::factory{}.CreateRenderer(window_title, w, h))
    {
    }

    RenderSystem::~RenderSystem() = default;

    void RenderSystem::start_draw() { realRender->start_draw(); }

    void RenderSystem::end_draw() { realRender->end_draw(); }

    void RenderSystem::update(EntityManager &entityManager)
    {
        entityManager.render_comp.ForEach(
            [&](CMP::render &render)
            {
                realRender->RenderModel(*render.model, render.position, render.axis_of_rotation, render.rotation, render.scale,
                                        render.color);
            });
    }

    void RenderSystem::DrawTextHUD(const char *text, int posX, int posY, int fontSize, int color)
    {
        realRender->DrawTextHUD(text, posX, posY, fontSize, color);
    }
    int RenderSystem::MeasureTextHUD(const char *text, int fontSize)
    {
        return realRender->MeasureTextHUD(text, fontSize);
    }

    void RenderSystem::DrawRectangleHUD(int posX, int posY, int width, int height, int color)
    {
        realRender->DrawRectangleHUD(posX, posY, width, height, color);
    }

    void RenderSystem::DrawRectangleLinesHUD(int posX, int posY, int width, int height, int color)
    {
        realRender->DrawRectangleLinesHUD(posX, posY, width, height, color);
    }
    void RenderSystem::DrawTextureHUD(const char *imagePath, int posX, int posY, int width, int height)
    {
        realRender->DrawTextureHUD(imagePath, posX, posY, width, height);
    }
    int RenderSystem::MeasureText(std::string text, int fontSize) { return realRender->MeasureText(text, fontSize); }

    void RenderSystem::LoadSkybox(const char *shaderVs, const char *shaderFs, const char *skyboxImagePath)
    {
        realRender->LoadSkybox(shaderVs, shaderFs, skyboxImagePath);
    }

    void RenderSystem::DrawSkybox() { realRender->DrawSkybox(); }

    void RenderSystem::UnloadSkybox() { realRender->UnloadSkybox(); }

    bool RenderSystem::windowNotClosed() { return realRender->ShouldWindowClose(); }
    void RenderSystem::killWindow() { realRender->terminateWindow(); }
    void RenderSystem::SetTargetFPS(int fps) { realRender->SetTargetFPS(fps); }

    void RenderSystem::debugDraw(EntityManager &entityManager, ComponentGroup &waypointsList)
    {
        // Dibujar waypoints
        for (EcsTypes::key_type pointKey : waypointsList.components)
        {
            CMP::waypoint *wp = entityManager.waypoint_comp.GetByKey(pointKey);
            if (wp)
            {
                realRender->DrawSphere(wp->position, wp->radius, 0xFF0000FF);
                realRender->DrawSphereWires(wp->position, wp->radius, 8, 8, 0x800000FF);
            }
        }
        // Dibujar información de followers
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponentPair<CMP::waypoint_follower, CMP::physic>())
                {
                    CMP::waypoint_follower *follower = entityManager.waypoint_follower_comp.Get(&en);
                    CMP::physic *physic = entityManager.physics_comp.Get(&en);
                    if (follower->current_waypoint < static_cast<int>(waypointsList.components.size()))
                    {
                        CMP::waypoint *wp = entityManager.waypoint_comp.GetByKey(waypointsList.components[follower->current_waypoint]);
                        if (wp)
                        {
                            const auto targetWaypoint = wp;

                            // Dibujar línea desde follower al waypoint objetivo
                            realRender->DrawLine3D(physic->position, targetWaypoint->position);

                            // Dibujar esfera en el waypoint objetivo
                            realRender->DrawSphere(targetWaypoint->position, 0.8f, 0x008000FF);
                            realRender->DrawSphereWires(targetWaypoint->position, 0.8f, 10, 10, 0x00FF00FF);

                            // Texto informativo
                            // DrawText(TextFormat("Waypoint: %d/%d", follower->current_waypoint, waypointsList.components.size()), 10,
                            //          60, 20, DARKGRAY);
                        }
                    }
                }
            });
    }

    void RenderSystem::debugVista(EntityManager &entityManager)
    {
        entityManager.sensorial_perception_comp.ForEach(
            [&](CMP::percepcion_sensorial &sen)
            {
                realRender->DrawTriangle(sen.punto1, sen.punto2, sen.punto3, sen.color);
            });
    }

    // void RenderSystem::clean() { realRender->clean_Up(); }

} // namespace SYS
