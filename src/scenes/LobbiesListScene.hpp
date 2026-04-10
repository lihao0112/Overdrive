#pragma once
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../Global.hpp"
#include "../audio/FmodSoundEngine.hpp"
#include "../sys/soundsystem.hpp"
#include "Scene.hpp"

#include "../GameConfig.hpp"
#include <string>
#include <vector>

namespace SCENE
{

    // Escena de menú principal
    class LobbiesListScene : public Scene
    {
      public:
        LobbiesListScene(AUDIO::FmodSoundEngine &soundEngine, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem);
        ~LobbiesListScene() override = default;

        void init() override;
        void initUI() override;
        void update(float deltaTime) override;
        void render() override;
        void cleanup() override;

        bool shouldChangeScene() const override { return changeToScene != -1; }
        int getNextSceneId() const override { return changeToScene; }

        struct Lobby
        {
            int id;
            int hostId;
            int playerCount;
            int maxPlayerCount;
            std::string name;
            std::string hostName;

            int joinLobbyButtonId;
        };

      private:
        int playerId{};
        int changeToScene{-1};

        bool isCreatingLobby{};
        int exitButtonId, openMenuLobbyButtonId, createLobbyButtonId, cancelCreateLobbyButtonId;
        int lobbyNameTextFieldId, lobbyNameLengthTextId, lobbyPlayerCount2_ButtonId, lobbyPlayerCount4_ButtonId, lobbyPlayerCount8_ButtonId, lobbyPlayerCount12_ButtonId;
        int newLobbyMaxPlayerCount = 8;

        void UpdateLobbyList();

        std::vector<Lobby> lobbies{};

        // Sistema de audio
        EntityManager entityManager;
        AUDIO::FmodSoundEngine &soundEngine;
        SYS::SoundSystem soundSystem;
        Entity *musicEntity{nullptr};

        void handleInput();
    };
} // namespace SCENE
