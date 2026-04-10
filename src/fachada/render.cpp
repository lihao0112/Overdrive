#include "render.hpp"
#include "estructures/models/raylibRender.hpp"
#include <cstddef>
#include <cstdint>
#include <raylib.h>
#include <rlgl.h>

namespace NM
{
    void Render::start_draw()
    {
        BeginDrawing();
        ClearBackground(GetColor(0xF5F5F5FF));
    }

    void Render::end_draw() { EndDrawing(); }

    void Render::RenderModel(const Modelo &model, Vector3D position, Vector3D axis_of_rotation, float rotation, Vector3D scale,
                             size_t color)
    {
        auto const *raylib_model = dynamic_cast<const raylibModelo *>(&model);
        if (raylib_model == nullptr)
        {
            return;
        }

        Vector3 position2 = {position.getX(), position.getY(), position.getZ()};
        Vector3 axis_of_rotation2 = {axis_of_rotation.getX(), axis_of_rotation.getY(), axis_of_rotation.getZ()};
        Vector3 scale2 = {scale.getX(), scale.getY(), scale.getZ()};

        DrawModelEx(raylib_model->rawModel(), position2, axis_of_rotation2, rotation, scale2, coloredInt(static_cast<int>(color)));
    }

    void Render::CloseWindow() { ::CloseWindow(); }

    Render::Render(char const *window_title, uint32_t w, uint32_t h, bool fullScreen )
        : window_title_{window_title}, w_{w}, h_{h}, skyboxLoaded_(false), skyboxShader_(), skyboxModel_(), skyboxTexture_(), fullScreen_{ fullScreen }
    {
        // Mejor frame pacing en Windows: sincronizar swap con el refresco del monitor.
        SetConfigFlags(FLAG_VSYNC_HINT);
        InitWindow(static_cast<int>(w_), static_cast<int>(h_), window_title_);
        if ( fullScreen_ ) ToggleFullscreen();
        SetTraceLogLevel(LOG_WARNING);
    }

    Render::~Render()
    {
        unloadCachedTextures();
        if (skyboxLoaded_)
        {
            UnloadSkybox();
        }
    }

    void Render::DrawSphere(Vector3D position, float radius, int color)
    {
        Vector3 position_{position.x_, position.y_, position.z_};
        Color color_ = coloredInt(color);
        ::DrawSphere(position_, radius, color_);
    }

    void Render::DrawSphereWires(Vector3D position, float radius, int rings, int slices, int color)
    {
        Vector3 position_{position.x_, position.y_, position.z_};
        Color color_ = coloredInt(color);
        ::DrawSphereWires(position_, radius, rings, slices, color_);
    }

    void Render::DrawLine3D(Vector3D position, Vector3D waypoint_Position)
    {
        Vector3 position_{position.x_, position.y_, position.z_};
        Vector3 waypoint_position_{waypoint_Position.x_, waypoint_Position.y_, waypoint_Position.z_};
        ::DrawLine3D(position_, waypoint_position_, GetColor(0x00E430FF));
    }

    Color Render::coloredInt(int color)
    {
        return Color{static_cast<unsigned char>((color >> 24) & 0xFF), 
                     static_cast<unsigned char>((color >> 16) & 0xFF),
                     static_cast<unsigned char>((color >> 8) & 0xFF), 
                     static_cast<unsigned char>(color & 0xFF)};
    }

    void Render::DrawTextHUD(const char *text, int posX, int posY, int fontSize, int color)
    {
        ::DrawText(text, posX, posY, fontSize, coloredInt(color));
    }

    int Render::MeasureTextHUD(const char *text, int fontSize) { return ::MeasureText(text, fontSize); }

    int Render::MeasureText(std::string text, int fontSize) { return ::MeasureText(text.c_str(), fontSize); }

    void Render::DrawRectangleHUD(int posX, int posY, int width, int height, int color)
    {
        ::DrawRectangle(posX, posY, width, height, coloredInt(color));
    }

    void Render::DrawRectangleLinesHUD(int posX, int posY, int width, int height, int color)
    {
        ::DrawRectangleLines(posX, posY, width, height, coloredInt(color));
    }

    void Render::DrawTextureHUD(const char *imagePath, int posX, int posY, int width, int height)
    {
        if (imagePath == nullptr || width <= 0 || height <= 0)
            return;

        // Use cached texture to avoid repeated loading
        Texture2D texture = loadCachedTexture(imagePath);
        
        if (texture.id == 0)
            return;

        // Draw the texture scaled to the specified dimensions
        Rectangle srcRec = {0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)};
        Rectangle destRec = {static_cast<float>(posX), static_cast<float>(posY), static_cast<float>(width), static_cast<float>(height)};
        Vector2 origin = {0.0f, 0.0f};
        
        DrawTexturePro(texture, srcRec, destRec, origin, 0.0f, WHITE);
    }

    Texture2D Render::loadCachedTexture(const char *imagePath)
    {
        if (imagePath == nullptr)
            return Texture2D{0};

        std::string path(imagePath);
        
        // Check if texture is already cached
        auto it = textureCache_.find(path);
        if (it != textureCache_.end())
        {
            return it->second;
        }

        // Load texture
        Texture2D texture = LoadTexture(imagePath);
        
        // Cache it if loaded successfully
        if (texture.id != 0)
        {
            textureCache_[path] = texture;
        }

        return texture;
    }

    void Render::unloadCachedTextures()
    {
        for (auto &pair : textureCache_)
        {
            if (pair.second.id != 0)
            {
                UnloadTexture(pair.second);
            }
        }
        textureCache_.clear();
    }

    void Render::DrawTriangle(Vector3D &v1, Vector3D &v2, Vector3D &v3, uint32_t color)
    {
        DrawTriangle3D({v1.x_, v1.y_, v1.z_}, {v2.x_, v2.y_, v2.z_}, {v3.x_, v3.y_, v3.z_}, coloredInt(static_cast<int>(color)));
    }

    void Render::LoadSkybox(const char *shaderVs, const char *shaderFs, const char *skyboxImagePath)
    {
        shaderFs = "Assets/Shaders/skybox.fs";
        shaderVs = "Assets/Shaders/skybox.vs";
        if (skyboxLoaded_)
        {
            return;
        }

        if (!FileExists(shaderVs) || !FileExists(shaderFs))
        {
            TraceLog(LOG_WARNING, "Skybox shaders not found: %s , %s", shaderVs, shaderFs);
            return;
        }

        if (!FileExists(skyboxImagePath))
        {
            TraceLog(LOG_WARNING, "Skybox image not found: %s", skyboxImagePath);
            return;
        }

        skyboxShader_ = LoadShader(shaderVs, shaderFs);

        int environmentMapLoc = GetShaderLocation(skyboxShader_, "environmentMap");
        int skyboxTextureUnit = MATERIAL_MAP_CUBEMAP;
        SetShaderValue(skyboxShader_, environmentMapLoc, &skyboxTextureUnit, SHADER_UNIFORM_INT);

        Mesh cube = GenMeshCube(1.0f, 1.0f, 1.0f);
        skyboxModel_ = LoadModelFromMesh(cube);
        skyboxModel_.materials[0].shader = skyboxShader_;

        Image skyboxImage = LoadImage(skyboxImagePath);
        skyboxTexture_ = LoadTextureCubemap(skyboxImage, CUBEMAP_LAYOUT_AUTO_DETECT);
        UnloadImage(skyboxImage);

        skyboxModel_.materials[0].maps[MATERIAL_MAP_CUBEMAP].texture = skyboxTexture_;

        skyboxLoaded_ = true;
    }

    void Render::DrawSkybox()
    {
        if (!skyboxLoaded_)
        {
            return;
        }

        rlDisableBackfaceCulling();
        rlDisableDepthMask();
        DrawModel(skyboxModel_, {0.0f, 0.0f, 0.0f}, 1.0f, GetColor(0xFFFFFFFF));
        rlEnableDepthMask();
        rlEnableBackfaceCulling();
    }

    void Render::UnloadSkybox()
    {
        if (!skyboxLoaded_)
        {
            return;
        }

        UnloadTexture(skyboxTexture_);
        UnloadModel(skyboxModel_);
        UnloadShader(skyboxShader_);
        skyboxLoaded_ = false;
    }

    bool Render::ShouldWindowClose() { return WindowShouldClose(); }

    void Render::SetTargetFPS(int fps) { ::SetTargetFPS(fps); }
    
    int Render::GetFPS() { return ::GetFPS(); }

    void Render::setFullScreen() {
        if (fullScreen_) return;
        fullScreen_ = true;

        // Guardamos tamaño actual por si queremos volver
        w_ = GetScreenWidth();
        h_ = GetScreenHeight();

        // Cambiamos a fullscreen
        ToggleFullscreen();
    }

    void Render::setWindowedScreen(uint32_t w, uint32_t h) {
        if (!fullScreen_) return;
        fullScreen_ = false;

        w_ = w;
        h_ = h;

        // Salimos de fullscreen si estaba activo y ajustamos tamaño
        if (IsWindowFullscreen()) ToggleFullscreen();
        SetWindowSize(w_, h_);
    }

} // namespace NM
