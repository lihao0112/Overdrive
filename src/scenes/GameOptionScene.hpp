#pragma once

#include "../audio/FmodSoundEngine.hpp"
#include "Scene.hpp"

namespace SCENE
{
    class GameOptionScene : public Scene
    {
      public:
        explicit GameOptionScene(AUDIO::FmodSoundEngine &soundEngine, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem);
        ~GameOptionScene() override = default;

        void init() override;
        void initUI() override;
        void update(float deltaTime) override;
        void render() override;
        void cleanup() override;

        bool shouldChangeScene() const override { return changeToScene != -1; }
        int getNextSceneId() const override { return changeToScene; }

      private:
        int changeToScene{-1};
        int lap1ButtonId{-1};
        int lap2ButtonId{-1};
        int lap3ButtonId{-1};
        int lap4ButtonId{-1};
        int lap5ButtonId{-1};
        int option4ButtonId{-1};
        int option8ButtonId{-1};

        int circuitSmallButtonId{-1};
        int circuitMediumButtonId{-1};
        int circuitLargeButtonId{-1};

        enum class CircuitSize
        {
            Small,
            Medium,
            Large
        };
        CircuitSize circuitSize;

        int backButtonId{-1};

        AUDIO::FmodSoundEngine &soundEngine;

        void handleInput();
        void refreshLapButtonsSelection();
        void refreshCircuitButtonsSelection();
    };
} // namespace SCENE
