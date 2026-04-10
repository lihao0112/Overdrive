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
    class LobbyScene : public Scene
    {
      public:
        LobbyScene(AUDIO::FmodSoundEngine &soundEngine, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem);
        ~LobbyScene() override = default;

        void init() override;
        void initUI() override;
        void update(float deltaTime) override;
        void render() override;
        void cleanup() override;

        bool shouldChangeScene() const override { return changeToScene != -1; }
        int getNextSceneId() const override { return changeToScene; }

        void AddPlayer(const std::string &playerName, int playerId, bool isHost);
        void RemovePlayer(int index);
        void UpdatePlayersList();

        void AddChat(int playerId, const std::string &message);

        struct PlayerSlot
        {
            bool isHost{};
            int playerId{};
            int lobbyId{};
            int playerScore{};
            int mainButtonId{}, banButtonId{}, reportButtonId{}, pointsTextId{}, pointsStaticTextId{};
            std::string playerName{};
        };

      private:
        bool isHost{};
        int playerId{}, lobbyId{};
        int chatMaxLines = 22;
        int changeToScene{-1};
        // Sistema de audio
        EntityManager entityManager;
        AUDIO::FmodSoundEngine &soundEngine;
        SYS::SoundSystem soundSystem;
        Entity *musicEntity{nullptr};

        int lobbyNameTextId, exitLobbyButtonId, chatTextId, chatTextFieldId, hideReportMenuButtonId, startGameButtonId;

        int select_Procedural_ButtonId, select_Prebuild_ButtonId, select_Community_ButtonId;
        int select_Laps1_ButtonId, select_Laps2_ButtonId, select_Laps3_ButtonId, select_Laps4_ButtonId, select_Laps5_ButtonId;
        int select_Small_ButtonId, select_Normal_ButtonId, select_Large_ButtonId;

        enum CircuitStyle
        {
            Procedural,
            Prebuilt,
            Community,
        };
        CircuitStyle selected_CircuitStyle{CircuitStyle::Procedural};

        enum CircuitSize
        {
            Small,
            Normal,
            Large,
        };
        CircuitSize selected_CircuitSize{CircuitSize::Normal};

        int selected_LapCount{3};

        std::vector<PlayerSlot> playersData{};

        void handleInput();
        bool SettingsHandleInput();
        void ReceiveChats();
        void UpdateSettings();
    };
} // namespace SCENE
