#pragma once
#include <memory>
#include <unordered_map>
#include "Scene.hpp"

namespace SCENE {
    // Gestor de escenas
    class SceneManager {
    public:
        SceneManager();
        ~SceneManager();
        
        // Registrar una escena con un ID
        void registerScene(int sceneId, std::unique_ptr<Scene> scene);
        
        // Cambiar a una escena específica
        void changeScene(int sceneId);
        
        // Obtener la escena actual
        Scene* getCurrentScene() const;
        
        // Actualizar la escena actual
        void update(float deltaTime);
        
        // Renderizar la escena actual
        void render();
        
        // Verificar si hay una escena activa
        bool hasActiveScene() const;
        
    private:
        std::unordered_map<int, std::unique_ptr<Scene>> scenes;
        Scene* currentScene{nullptr};
        int currentSceneId{-1};
        
        void cleanupCurrentScene();
    };
}
