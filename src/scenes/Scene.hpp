#pragma once

#include "../sys/inputsystem.hpp"
#include "../sys/rendersystem.hpp"

namespace SCENE {
    // Interfaz base para todas las escenas
    class Scene {
    public:
        Scene(SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem)
            : renderSystem(renderSystem), inputSystem(inputSystem) {}
        virtual ~Scene() = default;
        
        // Inicializar la escena
        virtual void init() = 0;

        virtual void initUI() = 0;
        
        // Actualizar lógica de la escena
        virtual void update(float deltaTime) = 0;
        
        // Renderizar la escena
        virtual void render() = 0;
        
        // Limpiar recursos de la escena
        virtual void cleanup() = 0;
        
        // Verificar si la escena debe cambiar
        virtual bool shouldChangeScene() const { return false; }
        
        // Obtener ID de la siguiente escena
        virtual int getNextSceneId() const { return -1; }

      protected:
        SYS::RenderSystem &renderSystem;
        SYS::InputSystem &inputSystem;
    };
}
