#pragma once
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../audio/FmodSoundEngine.hpp"
#include "../sys/soundsystem.hpp"
#include "Scene.hpp"

#include "../GameConfig.hpp"

namespace SCENE
{

    // Escena de menú principal
    class MenuScene : public Scene
    {
      public:
        MenuScene(AUDIO::FmodSoundEngine &soundEngine, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem);
        ~MenuScene() override = default;

        void init() override;
        void initUI() override;
        void update(float deltaTime) override;
        void render() override;
        void cleanup() override;

        bool shouldChangeScene() const override { return changeToScene != -1; }
        int getNextSceneId() const override { return changeToScene; }

      private:
        int changeToScene{-1};
        int selectedOption{0};
        const int totalOptions{4};
        // Sistema de audio
        EntityManager entityManager;
        AUDIO::FmodSoundEngine &soundEngine;
        SYS::SoundSystem soundSystem;
        Entity *musicEntity{nullptr};

        int singlePlayerButtonId, multiplayerButtonId, settingsButtonId, configureServerButtonId, quitButtonId;
        // Nota: Se eliminaron los botones redundantes y el sistema de input de IP
        // Todo el sistema multijugador se maneja ahora en SalaScene

        bool isRegistering = false, isChangingName = false, isConfiguringServer = false;
        int registerNameTextFieldId, registerNameCountTextId, registerButtonId;
        int changeNameTextFieldId, changeNameCountTextId, changeNameButtonId, changeNameMainButtonId, changeNameCancelButtonId;
        
        // Variables para configuración del servidor
        int serverIPTextFieldId, serverPortTextFieldId;
        int serverConfigStatusTextId;
        int testConnectionButtonId, saveServerConfigButtonId, cancelServerConfigButtonId;

        void handleInput();
        void renderMenu();
    };
} // namespace SCENE
