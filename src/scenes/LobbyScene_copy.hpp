#pragma once
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../audio/FmodSoundEngine.hpp"
#include "../sys/soundsystem.hpp"
#include "Scene.hpp"
#include "../Network/shared_net/NetProtocol.h"

#include "../GameConfig.hpp"
#include <string>
#include <vector>

namespace SCENE
{

    // Escena de lobby (copia para desarrollo)
    class LobbyScene_copy : public Scene
    {
      public:
        LobbyScene_copy(AUDIO::FmodSoundEngine &soundEngine, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem);
        ~LobbyScene_copy() override = default;

        void init() override;
        void initUI() override;
        void update(float deltaTime) override;
        void render() override;
        void cleanup() override;

        bool shouldChangeScene() const override { return changeToScene != -1; }
        int getNextSceneId() const override { return changeToScene; }

        struct PlayerSlot
        {
            int playerId;
            int banPlayerButtonId;
            int reportPlayerButtonId;
            std::string playerData;
            std::string playerName;
        };

      private:
        int changeToScene{-1};
        // Sistema de audio
        EntityManager entityManager;
        AUDIO::FmodSoundEngine &soundEngine;
        SYS::SoundSystem soundSystem;
        Entity *musicEntity{nullptr};

        int lobbyNameTextId;
        int nameTextFieldId;
        int continueButtonId;
        std::vector<PlayerSlot> playersData{};
        std::string playerName;
        bool inLobby{false};

        void handleInput();
        void initNameInputUI();
        void initLobbyUI();
        void updateLobbyState();
        void UpdatePlayersList(const NetLobbyUpdatePacket& lobbyState);
    };
} // namespace SCENE
