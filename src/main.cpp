#pragma once

#include "Global.hpp"
#include "GameConfig.hpp"
#include "UI/UI.hpp"
#include "audio/FmodSoundEngine.hpp"
#include "scenes/GameScene.hpp"
#include "scenes/GameOptionScene.hpp"
#include "scenes/LobbiesListScene.hpp"
#include "scenes/LobbyScene.hpp"
#include "scenes/MenuScene.hpp"
#include "scenes/SceneIds.h"
#include "scenes/SceneManager.hpp"
#include "scenes/SettingsScene.hpp"
#include "scenes/SalaScene.hpp"
#include "sys/rendersystem.hpp"
#include "utils/PlatformUtils.hpp"
#include <cstdlib>
#include <iostream>

Preferences preferences;

static const std::string playerDataFilePath = "Assets/Saves/Player/PlayerData.txt";

float getTime() { return static_cast<float>(Platform::GetTime()); }

float getFrameTime()
{
    static double lastTime = Platform::GetTime();
    static float smoothedDelta = 1.0f / 60.0f;

    const double currentTime = Platform::GetTime();
    float rawDelta = static_cast<float>(currentTime - lastTime);
    lastTime = currentTime;

    // Protege contra saltos grandes (alt-tab, hitch del SO) que producen tirones visibles.
    if (rawDelta < 0.0f)
        rawDelta = smoothedDelta;
    if (rawDelta > 0.1f)
        rawDelta = 0.1f;

    // Suavizado exponencial del delta para estabilizar el pacing percibido.
    constexpr float alpha = 0.15f;
    smoothedDelta += (rawDelta - smoothedDelta) * alpha;
    return smoothedDelta;
}

int main()
{
    std::cout << "=== Starting Waypoints ECS Application ===" << std::endl;

    // Inicializar networking (necesario en Windows)
    if (!Platform::InitializeNetworking())
    {
        std::cerr << "Failed to initialize networking" << std::endl;
        return 1;
    }

    if (!LoadPreferences(preferences, playerDataFilePath))
    {
        std::cerr << "Failed to read preferences file" << std::endl;
        return 1;
    }

    // Cargar configuración del servidor
    GameConfig::LoadServerConfig();
    std::cout << "[Main] Server configuration loaded: " 
              << GameConfig::serverIP << ":" << GameConfig::serverPort << std::endl;

    // Crear sistemas base
    SYS::RenderSystem renderSystem{"ABP - Game Scene", 1280, 720}; // Aspecto 16:9
    SYS::InputSystem inputSystem{ *renderSystem.getRender() };

    // Crear motor de audio global
    AUDIO::FmodSoundEngine soundEngine;

    // Crear gestor de escenas
    SCENE::SceneManager sceneManager;

    // Iniciar sistema de UI
    UI::Init(renderSystem, inputSystem);

    // Registrar escenas (pasando referencia al soundEngine)
    sceneManager.registerScene(SCENE::SCENE_MENU, std::make_unique<SCENE::MenuScene>(soundEngine, renderSystem, inputSystem));
    sceneManager.registerScene(SCENE::SCENE_GAME, std::make_unique<SCENE::GameScene>(soundEngine, renderSystem, inputSystem));
    sceneManager.registerScene(SCENE::SCENE_GAME_OPTIONS, std::make_unique<SCENE::GameOptionScene>(soundEngine, renderSystem, inputSystem));
    sceneManager.registerScene(SCENE::SCENE_SETTINGS, std::make_unique<SCENE::SettingsScene>(soundEngine, renderSystem, inputSystem));
    sceneManager.registerScene(SCENE::SCENE_LOBBIES_LIST, std::make_unique<SCENE::LobbiesListScene>(soundEngine, renderSystem, inputSystem));
    sceneManager.registerScene(SCENE::SCENE_LOBBY, std::make_unique<SCENE::LobbyScene>(soundEngine, renderSystem, inputSystem));

    // Empezar con la escena de menú
    sceneManager.changeScene(SCENE::SCENE_MENU);

    // Bucle principal
    float deltaTime = 0.0f;
    bool shouldExit = false;

    // Cap por plataforma centralizado en PlatformUtils (override opcional por entorno).
    int targetFps = Platform::DefaultTargetFps();
    if (const char* envTargetFps = std::getenv("ABP_TARGET_FPS"); envTargetFps != nullptr)
    {
        const int parsed = std::atoi(envTargetFps);
        if (parsed > 0)
            targetFps = parsed;
    }
    renderSystem.SetTargetFPS(targetFps);

    while (!renderSystem.windowNotClosed() && !shouldExit)
    {
        deltaTime = getFrameTime();

        // Actualizar escena actual
        sceneManager.update(deltaTime);

        // Renderizar escena actual
        sceneManager.render();

        // Verificar si la escena actual quiere salir
        auto *currentScene = sceneManager.getCurrentScene();
        if (currentScene && currentScene->shouldChangeScene())
        {
            int nextSceneId = currentScene->getNextSceneId();

            if (nextSceneId == -2)
            { // Código especial para salir
                shouldExit = true;
                std::cout << "Exiting application..." << std::endl;
            }
            else if (nextSceneId >= 0)
            {
                // Cambiar a otra escena
                sceneManager.changeScene(nextSceneId);
            }
        }
    }

    std::cout << "=== Application Shutdown ===" << std::endl;

    renderSystem.killWindow();

    // Limpiar networking
    Platform::CleanupNetworking();

    return 0;
}
