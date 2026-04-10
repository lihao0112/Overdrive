#include "SceneManager.hpp"
#include <iostream>

namespace SCENE {
    
    SceneManager::SceneManager() = default;
    
    SceneManager::~SceneManager() {
        cleanupCurrentScene();
    }
    
    void SceneManager::registerScene(int sceneId, std::unique_ptr<Scene> scene) {
        if ( scene == nullptr ) return;
        scenes[sceneId] = std::move(scene);
    }
    
    void SceneManager::changeScene(int sceneId) {
        auto it = scenes.find(sceneId);
        if (it == scenes.end()) {
            std::cout << "Error: Scene with ID " << sceneId << " not found!" << std::endl;
            return;
        }
        
        // Limpiar escena actual
        cleanupCurrentScene();
        
        // Cambiar a nueva escena
        currentScene = it->second.get();
        currentSceneId = sceneId;
        
        // Inicializar nueva escena
        if (currentScene) {
            currentScene->init();
        }
    }
    
    Scene* SceneManager::getCurrentScene() const {
        return currentScene;
    }
    
    void SceneManager::update(float deltaTime) {
        if (currentScene) {
            currentScene->update(deltaTime);
            
            // Verificar si la escena quiere cambiar
            if (currentScene->shouldChangeScene()) {
                int nextSceneId = currentScene->getNextSceneId();
                if (nextSceneId != -1) {
                    changeScene(nextSceneId);
                }
            }
        }
    }
    
    void SceneManager::render() {
        if (currentScene) {
            currentScene->render();
        }
    }
    
    bool SceneManager::hasActiveScene() const {
        return currentScene != nullptr;
    }
    
    void SceneManager::cleanupCurrentScene() {
        if (currentScene) {
            currentScene->cleanup();
            currentScene = nullptr;
            currentSceneId = -1;
        }
    }
}
