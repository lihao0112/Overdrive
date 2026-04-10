#include "miRender.hpp"
#include "NeverMind.hpp"
#include "color.hpp"
#include "estructures/models/gestor_de_recursos/resource/Resource_Type/Texture/TextureResource.hpp"
#include "estructures/models/gestor_de_recursos/resource_manager.hpp"
#include "estructures/models/miRender.hpp"
#include "fonts/font.hpp"
#include "shaders/CShader.hpp"
#include "skybox.hpp"

#include <GL/glext.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <exception>
#include <stb/stb_image.h>

#include <cstddef>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <iterator>
#include <memory>
#include <print>
#include <string>
#include <vector>

namespace NM
{
    Resource_Manager& rm = Resource_Manager::Instance();

    void miRender::setCameraMatrices(const glm::mat4 &view, const glm::mat4 &projection) const
    {
        currentView_ = view;
        currentProjection_ = projection;
    }

    miRender::miRender(char const *window_title, uint32_t w, uint32_t h, bool fullScreen)
        : window_title_{window_title}, myFont{}, fullScreen_{fullScreen}
    {
        if (w < 0 || h < 0)
        {
            w = 800;
            h = 600;
        }

        w_ = w;
        h_ = h;

        if (glfwInit() == GLFW_FALSE)
        {
            std::print("Error al inicializar GLFW\n");
            return;
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

        int major, minor, rev;
        glfwGetVersion(&major, &minor, &rev);
        std::print("Ejecutando version {}.{} de GLFW\nRevision:{}\n\n\n\n\n\n\n", major, minor, rev);

        if (!fullScreen_)
            window_ = glfwCreateWindow(w_, h_, window_title_, nullptr, nullptr);
        else
            window_ = glfwCreateWindow(w_, h_, window_title_, glfwGetPrimaryMonitor(), nullptr);

        if (window_ == nullptr)
        {
            std::print("Error al cargar la ventana\n");
            return;
        }

        glfwMakeContextCurrent(window_);
        glewExperimental = true;

        const GLubyte *version{glGetString(GL_VERSION)};
        std::print("Version de OPENGL utilizada: {}.\n\n\n\n\n\n\n", reinterpret_cast<const char *>(version));

        glGetIntegerv(GL_MAJOR_VERSION, &major);
        glGetIntegerv(GL_MINOR_VERSION, &minor);
        std::print("Version de OPENGL utilizada en el programa:{}.{}\n\n\n\n\n\n", major, minor);

        if (glewInit() != GLEW_OK)
        {
            std::print(" Fallo al inicializar GLEW\n");
            return;
        }

        if (!myFont.loadFont("BoldPixels.ttf", 60))
        {
            std::print("Error al cargar la fuente\n");
        }
        else
            std::cout << "Fuente cargada\n";

        genBuffers();
    }

    int miRender::GetFPS()
    {
        static double lastTime = glfwGetTime();
        static int frameCount = 0;
        static int cachedFps = 0;

        frameCount++;
        double now = glfwGetTime();
        double elapsed = now - lastTime;
        if (elapsed >= 1.0)
        {
            cachedFps = static_cast<int>(static_cast<double>(frameCount) / elapsed);
            frameCount = 0;
            lastTime = now;
        }

        return cachedFps;
    }

    void miRender::SetTargetFPS(int fps)
    {
        // En GLFW se puede controlar mediante vsync
        // Si fps > 0, activamos vsync (1), si no, lo desactivamos (0)
        if (window_ != nullptr)
        {
            glfwSwapInterval(fps > 0 ? 1 : 0);
        }
    }
    void miRender::RenderModel(const Modelo &model, Vector3D position, Vector3D axis_of_rotation, float rotation, Vector3D scale,
                               size_t color)
    {
        glm::mat4 modelMat(1.0f);
        modelMat = glm::translate(modelMat, glm::vec3(position.x_, position.y_, position.z_));
        modelMat =
            glm::rotate(modelMat, glm::radians(rotation), glm::vec3(axis_of_rotation.x_, axis_of_rotation.y_, axis_of_rotation.z_));
        modelMat = glm::scale(modelMat, glm::vec3(scale.x_, scale.y_, scale.z_));
        RenderModel(model, modelMat, color);
    }

    void miRender::RenderModel(const Modelo &model, const glm::mat4 &modelMatrix, std::size_t color)
    {
        auto const *mi_model = dynamic_cast<const miModelo *>(&model);
        if (mi_model == nullptr)
        {
            return;
        }

        const auto &meshes = mi_model->getMeshes();
        const auto &materials = mi_model->getMaterials();
        const auto &materialIndices = mi_model->getMeshMaterialIndices();

        spModels.useProgram();

        spModels.setMat4("model", &modelMatrix[0][0]);

        spModels.setVec3("viewPos", Vector3D{0.0f, 0.0f, 0.0f});
        spModels.setVec3("lightPos", Vector3D{10.0f, 10.0f, 10.0f});
        spModels.setVec3("lightColor", Vector3D{1.0f, 1.0f, 1.0f});

        const bool hasTint = (color != 0);
        (void) hasTint;

        for (std::size_t i = 0; i < meshes.size(); ++i)
        {
            if (!meshes[i])
                continue;

            if (i < materialIndices.size())
            {
                const unsigned int matIndex = materialIndices[i];
                if (matIndex < materials.size() && materials[matIndex])
                {
                    materials[matIndex]->apply(spModels);
                }
            }

            meshes[i]->draw();
        }
    }
    void miRender::start_draw()
    {
        if (window_ == nullptr)
        {
            return;
        }
        glfwPollEvents();
        glEnable(GL_DEPTH_TEST);
        glClearColor(1.f, 1.f, 1.f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void miRender::end_draw()
    {
        if (window_ == nullptr)
        {
            return;
        }
        glfwSwapBuffers(window_);
    }
    void miRender::DrawSphere(Vector3D position, float radius, int color) {}
    void miRender::DrawSphereWires(Vector3D position, float radius, int rings, int slices, int color) {}
    void miRender::DrawLine3D(Vector3D position, Vector3D waypoint_Position) {
        const glm::vec4 p0Clip = currentProjection_ * currentView_ * glm::vec4( position.x_, position.y_, position.z_, 1.0f );
        const glm::vec4 p1Clip =
            currentProjection_ * currentView_ * glm::vec4( waypoint_Position.x_, waypoint_Position.y_, waypoint_Position.z_, 1.0f );

        if (p0Clip.w == 0.0f || p1Clip.w == 0.0f) return;

        const glm::vec3 p0Ndc = glm::vec3(p0Clip) / p0Clip.w;
        const glm::vec3 p1Ndc = glm::vec3(p1Clip) / p1Clip.w;

        std::array< float, 6 > lineVerts = {p0Ndc.x, p0Ndc.y, p0Ndc.z, p1Ndc.x, p1Ndc.y, p1Ndc.z};

        const Color c = coloredInt(0x00E430FF);
        std::array< Color, 2 > lineColors = { c, c};

        spMain.useProgram();
        glUniform1i(glGetUniformLocation(spMain.getProgramID(), "uMode"), 0);
        
        bindRectangleBuffersa( &lineVerts[ 0 ], lineVerts.size(), 0 );
        bindRectangleBuffersa( &lineColors[ 0 ], lineColors.size(), 1 );

        render( GL_LINES, 2 );
    }

    // Funciones para HUD
    void miRender::DrawTextHUD(const char *text, int posX, int posY, int fontSize, int color)
    {
        myFont.Print(text, posX, posY, fontSize, coloredInt(color), w_, h_, spMain);
    }
    int miRender::MeasureTextHUD(const char *text, int fontSize)
    {
        if (text == nullptr || fontSize <= 0)
        {
            return 0;
        }
        // Raylib-like: measure pixel width by summing glyph advances.
        const float scale = static_cast<float>(fontSize) / 48.0f;
        float lineWidth = 0.0f;
        float maxWidth = 0.0f;
        for (const char *c = text; *c != '\0'; ++c)
        {
            if (*c == '\n')
            {
                if (lineWidth > maxWidth)
                {
                    maxWidth = lineWidth;
                }
                lineWidth = 0.0f;
                continue;
            }
            auto it = myFont.Characters_.find(*c);
            if (it == myFont.Characters_.end())
            {
                continue;
            }
            lineWidth += static_cast<float>(it->second.Advance >> 6) * scale;
        }
        if (lineWidth > maxWidth)
        {
            maxWidth = lineWidth;
        }
        if (maxWidth < 0.0f)
        {
            return 0;
        }
        return static_cast<int>(maxWidth + 0.5f);
    }
    void miRender::DrawRectangleHUD(int posX, int posY, int width, int height, int color)
    {
        glDisable(GL_DEPTH_TEST);
        spMain.useProgram();
        glUniform1i(glGetUniformLocation(spMain.getProgramID(), "uMode"), 0);
        
        std::array<float, 12> rectangleQuads = spawnRectangle( posX, posY, width, height );

        float rectangleColors[16];
        Color colorr = coloredInt(color);

        for (int i{0}; i < 16; i += 4)
        {
            rectangleColors[i] = colorr.r;
            rectangleColors[i + 1] = colorr.g;
            rectangleColors[i + 2] = colorr.b;
            rectangleColors[i + 3] = colorr.a;
        }

        bindRectangleBuffersa( &rectangleQuads[ 0 ], rectangleQuads.size() );

        glBindBuffer(GL_ARRAY_BUFFER, squareVBO_[1]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(rectangleColors), rectangleColors, GL_DYNAMIC_DRAW);

        glEnable(GL_BLEND);
        render(GL_TRIANGLE_STRIP, 4);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }

    template < typename T >
    void miRender::bindRectangleBuffersa( T* first, int size, int VBOType ) {
        T rectangleQuads[ size ];
        
        for ( int i{ 0 }; i < size; i++ ){
            rectangleQuads[ i ] = first[ i ];
        }

        glBindVertexArray(VAO_[0]);
        glBindBuffer(GL_ARRAY_BUFFER, squareVBO_[ VBOType ]);
        glBufferData(GL_ARRAY_BUFFER, sizeof( rectangleQuads ), rectangleQuads, GL_DYNAMIC_DRAW);
    }


    std::array< float, 12 > miRender::spawnRectangle( int posX, int posY, int width, int height ){
        std::array< float, 12 > rectangleQuads;

        float left = static_cast<float>(posX);
        float right = static_cast<float>(posX + width);
        float top = static_cast<float>(posY);
        float bottom = static_cast<float>(posY + height);

        float x1 = (2.0f * left / w_) - 1.0f;
        float x2 = (2.0f * right / w_) - 1.0f;
        float y1 = 1.0f - (2.0f * top / h_);
        float y2 = 1.0f - (2.0f * bottom / h_);

        rectangleQuads[0] = x1;
        rectangleQuads[1] = y1;
        rectangleQuads[2] = 0.0f;

        rectangleQuads[3] = x1;
        rectangleQuads[4] = y2;
        rectangleQuads[5] = 0.0f;

        rectangleQuads[6] = x2;
        rectangleQuads[7] = y1;
        rectangleQuads[8] = 0.0f;

        rectangleQuads[9] = x2;
        rectangleQuads[10] = y2;
        rectangleQuads[11] = 0.0f;

        return rectangleQuads;
    }

    void miRender::DrawRectangleLinesHUD(int posX, int posY, int width, int height, int color) {}

    void miRender::DrawTextureHUD(const char *imagePath, int posX, int posY, int width, int height) {
        if ( !imagePath ) return;
        Texture* texture;
        
        auto& rm_Textures = rm.getTextures();
            
        if ( rm_Textures.empty() ) {
            rm.push_back_textures( std::make_unique< Texture >( imagePath ) );
            texture = rm_Textures.back().get();
        } else {
            auto it = std::find_if( rm_Textures.begin(), rm_Textures.end(),
                [imagePath](const std::unique_ptr<Texture>& singleTex) {
                    return singleTex && singleTex->getTexturePath() == imagePath;
                });
        
            if ( it == rm_Textures.end() ) {
                rm.push_back_textures( std::make_unique< Texture >( imagePath ) );
                texture = rm_Textures.back().get();
            } else {
                texture = it->get();
            }
        }
        
        if ( !texture ) return;
        if ( !*texture ) return;
        glDisable(GL_DEPTH_TEST);
        spMain.useProgram();

        texture->bind( 0 );
        glUniform1i(glGetUniformLocation(spMain.getProgramID(),"gSampler"), 0);
        glUniform1i(glGetUniformLocation(spMain.getProgramID(),"uMode"), 2);

        std::array<float, 12> rectangleQuads = spawnRectangle( posX, posY, width, height );
        bindRectangleBuffersa( &rectangleQuads[ 0 ], 12 );

        float rectangleUVs[ 8 ] = {
            0.0f, 0.0f,
            0.0f, 1.0f,
            1.0f, 0.0f,
            1.0f, 1.0f
        };
        bindRectangleBuffersa( rectangleUVs, sizeof( rectangleUVs ), 2 );
        

        glEnable(GL_BLEND);
        render(GL_TRIANGLE_STRIP, 4);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);

        
    }

    void miRender::DrawTriangle(Vector3D &vertice1, Vector3D &vertice2, Vector3D &vertice3, uint32_t color) {}

    // Skybox
    void miRender::LoadSkybox(const char *shaderVs, const char *shaderFs, const char *skyboxImagePath)
    {
        sky_ = std::make_unique<Skybox>(skyboxImagePath, shaderVs, shaderFs);
    }
    void miRender::DrawSkybox()  {
        if (!sky_ || !*sky_) return;

        sky_->drawSky(currentView_, currentProjection_);
    }

    void miRender::UnloadSkybox() { sky_.reset(); }

    // void miRender::clean_Up() {}

    void miRender::CloseWindow()
    {
        if (window_ != nullptr)
        {
            glfwSetWindowShouldClose(window_, GLFW_TRUE);
        }
    }

    bool miRender::ShouldWindowClose()
    {
        if (window_ == nullptr)
        {
            return true;
        }
        return glfwWindowShouldClose(window_);
    }

    void miRender::terminateWindow()
    {
        if (window_ != nullptr)
        {
            glfwDestroyWindow(window_);
            window_ = nullptr;
        }
        glfwTerminate();
    }
    // Falta por implementar
    int miRender::MeasureText(std::string text, int fontSize) { return MeasureTextHUD(text.c_str(), fontSize); }

    void miRender::render(const GLenum mode, const int vertexNum)
    {
        glDrawArrays(mode, 0, vertexNum);
        glDisable(GL_BLEND);
    }

    Color miRender::coloredInt(int color)
    {
        return Color{static_cast< float >((color >> 24) & 0xFF) / 255, static_cast< float >((color >> 16) & 0xFF)  / 255,
                     static_cast< float >((color >> 8) & 0xFF)  / 255, static_cast< float >(color & 0xFF)  / 255};
    }

    void miRender::genBuffers()
    { // Modificar, no puede ser tan grande esta funcion, ademas de tener codigo "repetido"
        glGenBuffers(Number_of_VBO, squareVBO_);
        glGenBuffers(Number_of_VBO, triangleVBO_);
        glGenVertexArrays(Number_of_VAO, VAO_);

        glBindVertexArray(VAO_[0]);

        glBindBuffer(GL_ARRAY_BUFFER, squareVBO_[0]);
        glBufferData(GL_ARRAY_BUFFER, 12 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), 0);
        glEnableVertexAttribArray(0);

        glBindBuffer(GL_ARRAY_BUFFER, squareVBO_[1]);
        glBufferData(GL_ARRAY_BUFFER, 16 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
        glEnableVertexAttribArray(1);

        glBindBuffer(GL_ARRAY_BUFFER, squareVBO_[2]);
        glBufferData(GL_ARRAY_BUFFER, 8 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);
        glEnableVertexAttribArray(3);

        glBindVertexArray(0);

        shVertex.loadShader("Assets/pipelineRendering/shader.vert", GL_VERTEX_SHADER);
        shFragment.loadShader("Assets/pipelineRendering/shader.frag", GL_FRAGMENT_SHADER);

        spMain.createProgram();
        spMain.addShaderToProgram(&shVertex);
        spMain.addShaderToProgram(&shFragment);

        spMain.linkProgram();

        shVertexModels.loadShader("Assets/pipelineRendering/model3D.vert", GL_VERTEX_SHADER);
        shFragmentModels.loadShader("Assets/pipelineRendering/model3D.frag", GL_FRAGMENT_SHADER);

        spModels.createProgram();
        spModels.addShaderToProgram(&shVertexModels);
        spModels.addShaderToProgram(&shFragmentModels);

        spModels.linkProgram();
    }

    void miRender::setFullScreen()
    {
        if (fullScreen_)
            return;

        fullScreen_ = true;

        GLFWmonitor *monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode *mode = glfwGetVideoMode(monitor);
        w_ = mode->width;
        h_ = mode->height;

        changeWindowMode();

        // ✅ Sync with real framebuffer (important for DPI)
        int fbw, fbh;
        glfwGetFramebufferSize(window_, &fbw, &fbh);
        glViewport(0, 0, w_, h_);

        std::cout << "FULL: " << w_ << ":" << h_ << std::endl;
    }

    void miRender::setWindowedScreen(uint32_t w, uint32_t h)
    {
        // if ( !fullScreen_ ) return;
        fullScreen_ = false;
        w_ = w;
        h_ = h;
        changeWindowMode();
        std::cout << "WINDOW: " << w_ << ":" << h_ << std::endl;
    }

    void miRender::changeWindowMode()
    {
        const GLFWvidmode *mode = glfwGetVideoMode(glfwGetPrimaryMonitor());

        if (fullScreen_)
        {
            glfwSetWindowMonitor(window_, glfwGetPrimaryMonitor(), 0, 0, mode->width, mode->height, mode->refreshRate);

            // IMPORTANT: update internal resolution
            w_ = mode->width;
            h_ = mode->height;

            glViewport(0, 0, w_, h_);
        }
        else
        {
            glfwSetWindowMonitor(window_, nullptr, windowPosX_, windowPosY_, w_, h_, 0);

            glViewport(0, 0, w_, h_);
        }
    }

} // namespace NM
