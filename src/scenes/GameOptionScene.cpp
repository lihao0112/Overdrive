#include "GameOptionScene.hpp"

#include "../GameConfig.hpp"
#include "../UI/UI.hpp"
#include "SceneIds.h"

namespace SCENE
{
    GameOptionScene::GameOptionScene(AUDIO::FmodSoundEngine &se, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem)
        : Scene(renderSystem, inputSystem), soundEngine(se) {}

    void GameOptionScene::init() { initUI(); }

    void GameOptionScene::initUI()
    {
        UI::Clear();

        float centerX = renderSystem.getReferenceWidth() / 2.f;
        UI::AddImage(UI_Image::Template_Background(UI_Color::Black_90));
        UI::AddText(UI_Text("SINGLE PLAYER", Vector2D(centerX - 195.f, 120.f), 45, UI_Color::White));
        UI::AddText(UI_Text("Choose number of bots and laps", Vector2D(centerX - 192.f, 180.f), 24, UI_Color::White));

        if (GameConfig::raceLapCount < 1 || GameConfig::raceLapCount > 5)
        {
            GameConfig::raceLapCount = 3;
        }

        UI::AddText(UI_Text("LAPS", Vector2D(centerX - 30.f, 228.f), 25, UI_Color::White));
        const float lapButtonY = 265.f;
        const float lapButtonStartX = centerX - 175.f;
        const float lapButtonStep = 75.f;

        lap1ButtonId = UI::AddButton(UI_Button(
            UI_Image("", Vector2D(lapButtonStartX + lapButtonStep * 0.f, lapButtonY), Vector2D(50.f, 45.f), UI_Color::Black_85),
            UI_Text("1", Vector2D(0, 0), 24, UI_Color::White), UI_Alignment::Center, 0, 0, UI_Color::DarkGreen, UI_Color::Green));
        lap2ButtonId = UI::AddButton(UI_Button(
            UI_Image("", Vector2D(lapButtonStartX + lapButtonStep * 1.f, lapButtonY), Vector2D(50.f, 45.f), UI_Color::Black_85),
            UI_Text("2", Vector2D(0, 0), 24, UI_Color::White), UI_Alignment::Center, 0, 0, UI_Color::DarkGreen, UI_Color::Green));
        lap3ButtonId = UI::AddButton(UI_Button(
            UI_Image("", Vector2D(lapButtonStartX + lapButtonStep * 2.f, lapButtonY), Vector2D(50.f, 45.f), UI_Color::Black_85),
            UI_Text("3", Vector2D(0, 0), 24, UI_Color::White), UI_Alignment::Center, 0, 0, UI_Color::DarkGreen, UI_Color::Green));
        lap4ButtonId = UI::AddButton(UI_Button(
            UI_Image("", Vector2D(lapButtonStartX + lapButtonStep * 3.f, lapButtonY), Vector2D(50.f, 45.f), UI_Color::Black_85),
            UI_Text("4", Vector2D(0, 0), 24, UI_Color::White), UI_Alignment::Center, 0, 0, UI_Color::DarkGreen, UI_Color::Green));
        lap5ButtonId = UI::AddButton(UI_Button(
            UI_Image("", Vector2D(lapButtonStartX + lapButtonStep * 4.f, lapButtonY), Vector2D(50.f, 45.f), UI_Color::Black_85),
            UI_Text("5", Vector2D(0, 0), 24, UI_Color::White), UI_Alignment::Center, 0, 0, UI_Color::DarkGreen, UI_Color::Green));

        refreshLapButtonsSelection();

        UI::AddText(UI_Text("CIRCUIT SIZE", Vector2D(centerX - 95.f, 320.f), 25, UI_Color::White));

        const float circuitButtonY = 355.f;
        const float circuitButtonStartX = centerX - 175.f;
        const float circuitButtonStep = 120.f;

        circuitSmallButtonId = UI::AddButton(UI_Button(
            UI_Image("", Vector2D(circuitButtonStartX + circuitButtonStep * 0.f, circuitButtonY), Vector2D(100.f, 40.f),
                     UI_Color::Black_85),
            UI_Text("SMALL", Vector2D(0, 0), 20, UI_Color::White), UI_Alignment::Center, 0, 0, UI_Color::DarkGreen, UI_Color::Green));

        circuitMediumButtonId = UI::AddButton(UI_Button(
            UI_Image("", Vector2D(circuitButtonStartX + circuitButtonStep * 1.f, circuitButtonY), Vector2D(100.f, 40.f),
                     UI_Color::Black_85),
            UI_Text("MEDIUM", Vector2D(0, 0), 20, UI_Color::White), UI_Alignment::Center, 0, 0, UI_Color::DarkGreen, UI_Color::Green));

        circuitLargeButtonId = UI::AddButton(UI_Button(
            UI_Image("", Vector2D(circuitButtonStartX + circuitButtonStep * 2.f, circuitButtonY), Vector2D(100.f, 40.f),
                     UI_Color::Black_85),
            UI_Text("LARGE", Vector2D(0, 0), 20, UI_Color::White), UI_Alignment::Center, 0, 0, UI_Color::DarkGreen, UI_Color::Green));

        option4ButtonId = UI::AddButton(UI_Button(UI_Image::Template_Button("", Vector2D(centerX - 175.f, 500.f), Vector2D(350, 40)),
                                                  UI_Text("PLAY WITH 4 BOTS", Vector2D(0, 0), 24, UI_Color::Black)));
        option8ButtonId = UI::AddButton(UI_Button(UI_Image::Template_Button("", Vector2D(centerX - 175.f, 550.f), Vector2D(350, 40)),
                                                  UI_Text("PLAY WITH 8 BOTS", Vector2D(0, 0), 24, UI_Color::Black)));
        backButtonId = UI::AddButton(UI_Button(UI_Image::Template_Button("", Vector2D(centerX - 175.f, 600.f), Vector2D(350, 40)),
                                               UI_Text("BACK", Vector2D(0, 0), 24, UI_Color::Black)));

        circuitSize = CircuitSize::Small;
        UI::GetButton(circuitSmallButtonId).Select();
    }

    void GameOptionScene::update(float deltaTime [[maybe_unused]]) { handleInput(); }

    void GameOptionScene::handleInput()
    {
        if (UI::GetButton(lap1ButtonId).IsClicked())
        {
            GameConfig::raceLapCount = 1;
            refreshLapButtonsSelection();
            return;
        }

        if (UI::GetButton(lap2ButtonId).IsClicked())
        {
            GameConfig::raceLapCount = 2;
            refreshLapButtonsSelection();
            return;
        }

        if (UI::GetButton(lap3ButtonId).IsClicked())
        {
            GameConfig::raceLapCount = 3;
            refreshLapButtonsSelection();
            return;
        }

        if (UI::GetButton(lap4ButtonId).IsClicked())
        {
            GameConfig::raceLapCount = 4;
            refreshLapButtonsSelection();
            return;
        }

        if (UI::GetButton(lap5ButtonId).IsClicked())
        {
            GameConfig::raceLapCount = 5;
            refreshLapButtonsSelection();
            return;
        }
        if (UI::GetButton(circuitSmallButtonId).IsClicked())
        {
            circuitSize = CircuitSize::Small;
            GameConfig::mapId = rand() % 3; // 0–2
            refreshCircuitButtonsSelection();
            return;
        }

        if (UI::GetButton(circuitMediumButtonId).IsClicked())
        {
            circuitSize = CircuitSize::Medium;
            GameConfig::mapId = 3 + rand() % 3; // 3–5
            refreshCircuitButtonsSelection();
            return;
        }

        if (UI::GetButton(circuitLargeButtonId).IsClicked())
        {
            circuitSize = CircuitSize::Large;
            GameConfig::mapId = 6 + rand() % 3; // 6–8
            refreshCircuitButtonsSelection();
            return;
        }

        if (UI::GetButton(option4ButtonId).IsClicked())
        {
            GameConfig::raceCarCount = 4;
            if (GameConfig::mode == GameMode::Multiplayer)
            {
                changeToScene = SCENE_LOBBIES_LIST;
            }
            else
            {
                changeToScene = SCENE_GAME;
            }
            return;
        }

        if (UI::GetButton(option8ButtonId).IsClicked())
        {
            GameConfig::raceCarCount = 8;
            if (GameConfig::mode == GameMode::Multiplayer)
            {
                changeToScene = SCENE_LOBBIES_LIST;
            }
            else
            {
                changeToScene = SCENE_GAME;
            }
            return;
        }

        if (UI::GetButton(backButtonId).IsClicked())
        {
            changeToScene = SCENE_MENU;
        }
    }

    void GameOptionScene::render()
    {
        renderSystem.start_draw();
        UI::Render();
        renderSystem.end_draw();
    }

    void GameOptionScene::cleanup() { changeToScene = -1; }

    void GameOptionScene::refreshLapButtonsSelection()
    {
        UI::GetButton(lap1ButtonId).Unselect();
        UI::GetButton(lap2ButtonId).Unselect();
        UI::GetButton(lap3ButtonId).Unselect();
        UI::GetButton(lap4ButtonId).Unselect();
        UI::GetButton(lap5ButtonId).Unselect();

        switch (GameConfig::raceLapCount)
        {
        case 1:
            UI::GetButton(lap1ButtonId).Select();
            break;
        case 2:
            UI::GetButton(lap2ButtonId).Select();
            break;
        case 3:
            UI::GetButton(lap3ButtonId).Select();
            break;
        case 4:
            UI::GetButton(lap4ButtonId).Select();
            break;
        case 5:
            UI::GetButton(lap5ButtonId).Select();
            break;
        default:
            GameConfig::raceLapCount = 3;
            UI::GetButton(lap3ButtonId).Select();
            break;
        }
    }
    void GameOptionScene::refreshCircuitButtonsSelection()
    {
        UI::GetButton(circuitSmallButtonId).Unselect();
        UI::GetButton(circuitMediumButtonId).Unselect();
        UI::GetButton(circuitLargeButtonId).Unselect();

        switch (circuitSize)
        {
        case CircuitSize::Small:
            UI::GetButton(circuitSmallButtonId).Select();
            break;
        case CircuitSize::Medium:
            UI::GetButton(circuitMediumButtonId).Select();
            break;
        case CircuitSize::Large:
            UI::GetButton(circuitLargeButtonId).Select();
            break;
        }
    }
} // namespace SCENE
