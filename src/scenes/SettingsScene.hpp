#pragma once
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../Types/Vector2.hpp"
#include "../audio/FmodSoundEngine.hpp"
#include "../sys/soundsystem.hpp"
#include "Scene.hpp"

#include "../GameConfig.hpp"
#include <cstdint>
#include <vector>

namespace SCENE
{

    // Escena de menú principal
    class SettingsScene : public Scene
    {
      public:
        SettingsScene(AUDIO::FmodSoundEngine &soundEngine, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem);
        ~SettingsScene() override = default;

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

        int screenButtonId, graphicsButtonId, inputButtonId, audioButtonId, accountButtonId, goBackButtonId, applyButtonId;

        std::vector<int32_t> screenResolutionButtonIds;
        std::vector<Vector2D> screenResolutions;

        std::vector<int32_t> screenModeButtonIds;

        std::vector<int32_t> screenFPSLimitButtonIds;
        std::vector<int32_t> screenFPSLimit;

        int selectedScreenResolution{}, selectedScreenMode{}, selectedFPSLimit{};

        void handleInput();
        void renderMenu();
        enum Category
        {
            Screen,
            Graphics,
            Input,
            Audio,
            Account
        };
        void updateCategory();
        void applyOptions();
        void loadOptions();
        void saveOptions();
        Category selectedCategory;
    };
} // namespace SCENE
