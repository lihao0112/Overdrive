#include "SettingsScene.hpp"
#include "../FilesSystem/FilesManager.hpp"
#include "../UI/UI.hpp"

#include "SceneIds.h"

namespace SCENE
{

    SettingsScene::SettingsScene(AUDIO::FmodSoundEngine &se, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem)
        : Scene(renderSystem, inputSystem), entityManager(), soundEngine(se), soundSystem(soundEngine) {}

    void SettingsScene::init()
    {
        std::cout << "=== Initializing Settings Scene ===" << std::endl;

        // Crear entidad para música de menú
        // musicEntity = entityManager.AddEntity();
        // CMP::sound sound_cmp = CMP::sound{.sound_id = "menu_music", .volume = 0.6f, .loop = true, .is3d = false, .playOnStart =
        // true}; entityManager.sound_comp.Add(musicEntity, sound_cmp);
        screenResolutionButtonIds.reserve(16);
        screenResolutions.reserve(16);
        initUI();
    }
    void SettingsScene::initUI()
    {
        UI::Clear();
        /*UI::AddSlider(UI_Slider(UI_Image("", Vector2D(200, 200), Vector2D(200, 30), UI_Color::Red),
                                UI_Image("", Vector2D(0, 0), Vector2D(30, 30), UI_Color::White),
                                UI_Image("", Vector2D(100, 30), Vector2D(0, 0), UI_Color::Gray), UI_Text("", Vector2D(0, 0), 15)));
        */
        UI::AddText(UI_Text("SETTINGS", Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 25), 50, UI_Color::White));
        UI::AddImage(UI_Image::Template_Background(UI_Color::Black));
        UI_Image &secondBackground = UI::GetImage(UI::AddImage(UI_Image::Template_Background(UI_Color::DarkGray)));
        secondBackground.size = Vector2D(1000, 500) * renderSystem.getScale();
        secondBackground.position = Vector2D(150, 140) * renderSystem.getScale();
        float posX = 150;
        float separationX = 200;
        screenButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", Vector2D(posX, 100), Vector2D(200, 40), UI_Color::DarkGreen),
                                    UI_Text("SCREEN", Vector2D(0, 0), 25, UI_Color::Black)));
        posX += separationX;
        graphicsButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", Vector2D(posX, 100), Vector2D(200, 40), UI_Color::DarkGreen),
                                    UI_Text("GRAPHICS", Vector2D(0, 0), 25, UI_Color::Black)));
        posX += separationX;
        inputButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", Vector2D(posX, 100), Vector2D(200, 40), UI_Color::DarkGreen),
                                    UI_Text("INPUT", Vector2D(0, 0), 25, UI_Color::Black)));
        posX += separationX;
        audioButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", Vector2D(posX, 100), Vector2D(200, 40), UI_Color::DarkGreen),
                                    UI_Text("AUDIO", Vector2D(0, 0), 25, UI_Color::Black)));
        posX += separationX;
        accountButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", Vector2D(posX, 100), Vector2D(200, 40), UI_Color::DarkGreen),
                                    UI_Text("ACCOUNT", Vector2D(0, 0), 25, UI_Color::Black)));
        goBackButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", Vector2D(15, renderSystem.getReferenceHeight() - 50),
                                                              Vector2D(100, 40), UI_Color::Red),
                                    UI_Text("BACK", Vector2D(0, 0), 25, UI_Color::White)));
        applyButtonId = UI::AddButton(
            UI_Button(UI_Image::Template_Button(
                          "", Vector2D(renderSystem.getReferenceWidth() - 115, renderSystem.getReferenceHeight() - 50),
                          Vector2D(100, 40), UI_Color::Green),
                      UI_Text("APPLY", Vector2D(0, 0), 25, UI_Color::White)));

        UI::GetButton(screenButtonId).Select();
        selectedCategory = Category::Screen;
        // ------------------------------------------------------------------------------------------------
        // -------------------------------------------------- Screen menu ---------------------------------
        // ------------------------------------------------------------------------------------------------
        posX = 200;
        separationX = 102;
        float posY = 200;
        float separationY = 50;

        // -------------------------------------------------- Screen resolution submenu -------------------

        const float optionsButtonTextSize = 15;

        UI::AddText(UI_Text("Screen resolution", Vector2D(posX, posY), 20), Category::Screen);

        posX += 225;
        posY -= 5;
        screenResolutionButtonIds.push_back(UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY)),
                                                                    UI_Text("640x360", Vector2D(0, 0), optionsButtonTextSize),
                                                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::DarkGreen),
                                                          Category::Screen));
        screenResolutions.push_back({640, 360});

        posX += separationX;
        screenResolutionButtonIds.push_back(UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY)),
                                                                    UI_Text("960x540", Vector2D(0, 0), optionsButtonTextSize),
                                                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::DarkGreen),
                                                          Category::Screen));
        screenResolutions.push_back({960, 540});
        posX += separationX;
        screenResolutionButtonIds.push_back(UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY)),
                                                                    UI_Text("1280x720", Vector2D(0, 0), optionsButtonTextSize),
                                                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::DarkGreen),
                                                          Category::Screen));
        screenResolutions.push_back({1280, 720});
        posX += separationX;
        screenResolutionButtonIds.push_back(UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY)),
                                                                    UI_Text("1360x765", Vector2D(0, 0), optionsButtonTextSize),
                                                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::DarkGreen),
                                                          Category::Screen));
        screenResolutions.push_back({1360, 765});
        posX += separationX;
        screenResolutionButtonIds.push_back(UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY)),
                                                                    UI_Text("1600x900", Vector2D(0, 0), optionsButtonTextSize),
                                                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::DarkGreen),
                                                          Category::Screen));
        screenResolutions.push_back({1600, 900});
        posX += separationX;
        screenResolutionButtonIds.push_back(UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY)),
                                                                    UI_Text("1920x1080", Vector2D(0, 0), optionsButtonTextSize),
                                                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::DarkGreen),
                                                          Category::Screen));
        screenResolutions.push_back({1920, 1080});

        posX += separationX;
        screenResolutionButtonIds.push_back(UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY)),
                                                                    UI_Text("2560x1440", Vector2D(0, 0), optionsButtonTextSize),
                                                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::DarkGreen),
                                                          Category::Screen));
        screenResolutions.push_back({2560, 1440});

        posX = 200;
        posY += separationY + 5;

        // -------------------------------------------------- Screen mode submenu -------------------

        UI::AddText(UI_Text("Screen mode", Vector2D(posX, posY), 20), Category::Screen);

        posY -= 5;
        posX = 425;
        separationX = 132;
        separationY = 50;
        float buttonWidth = 130;

        screenModeButtonIds.push_back(
            UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY), Vector2D(buttonWidth, 30)),
                                    UI_Text("Full Screen", Vector2D(0, 0), optionsButtonTextSize), UI_Alignment::Center, 0, 0,
                                    UI_Color::Auto, UI_Color::DarkGreen),
                          Category::Screen));
        posX += separationX;
        screenModeButtonIds.push_back(
            UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY), Vector2D(buttonWidth, 30)),
                                    UI_Text("Windowed", Vector2D(0, 0), optionsButtonTextSize), UI_Alignment::Center, 0, 0,
                                    UI_Color::Auto, UI_Color::DarkGreen),
                          Category::Screen));
        posX += separationX;
        screenModeButtonIds.push_back(
            UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY), Vector2D(buttonWidth + 100, 30)),
                                    UI_Text("Borderless Windowed", Vector2D(0, 0), optionsButtonTextSize), UI_Alignment::Center, 0, 0,
                                    UI_Color::Auto, UI_Color::DarkGreen),
                          Category::Screen));

        posX = 200;
        posY += separationY + 5;
        // -------------------------------------------------- FPS limit submenu -------------------
        UI::AddText(UI_Text("FPS limit", Vector2D(posX, posY), 20), Category::Screen);

        posY -= 5;
        posX = 425;
        separationX = 77;
        separationY = 50;
        buttonWidth = 75;

        screenFPSLimitButtonIds.push_back(
            UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY), Vector2D(buttonWidth, 30)),
                                    UI_Text("Auto", Vector2D(0, 0), optionsButtonTextSize), UI_Alignment::Center, 0, 0, UI_Color::Auto,
                                    UI_Color::DarkGreen),
                          Category::Screen));
        screenFPSLimit.push_back(-1);

        posX += separationX;
        screenFPSLimitButtonIds.push_back(
            UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY), Vector2D(buttonWidth, 30)),
                                    UI_Text("15 FPS", Vector2D(0, 0), optionsButtonTextSize), UI_Alignment::Center, 0, 0,
                                    UI_Color::Auto, UI_Color::DarkGreen),
                          Category::Screen));
        screenFPSLimit.push_back(15);

        posX += separationX;
        screenFPSLimitButtonIds.push_back(
            UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY), Vector2D(buttonWidth, 30)),
                                    UI_Text("30 FPS", Vector2D(0, 0), optionsButtonTextSize), UI_Alignment::Center, 0, 0,
                                    UI_Color::Auto, UI_Color::DarkGreen),
                          Category::Screen));
        screenFPSLimit.push_back(30);

        posX += separationX;
        screenFPSLimitButtonIds.push_back(
            UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY), Vector2D(buttonWidth, 30)),
                                    UI_Text("60 FPS", Vector2D(0, 0), optionsButtonTextSize), UI_Alignment::Center, 0, 0,
                                    UI_Color::Auto, UI_Color::DarkGreen),
                          Category::Screen));
        screenFPSLimit.push_back(60);

        posX += separationX;
        screenFPSLimitButtonIds.push_back(
            UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY), Vector2D(buttonWidth, 30)),
                                    UI_Text("100 FPS", Vector2D(0, 0), optionsButtonTextSize), UI_Alignment::Center, 0, 0,
                                    UI_Color::Auto, UI_Color::DarkGreen),
                          Category::Screen));
        screenFPSLimit.push_back(100);

        posX += separationX;
        screenFPSLimitButtonIds.push_back(
            UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY), Vector2D(buttonWidth, 30)),
                                    UI_Text("120 FPS", Vector2D(0, 0), optionsButtonTextSize), UI_Alignment::Center, 0, 0,
                                    UI_Color::Auto, UI_Color::DarkGreen),
                          Category::Screen));
        screenFPSLimit.push_back(120);

        posX += separationX;
        screenFPSLimitButtonIds.push_back(
            UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY), Vector2D(buttonWidth, 30)),
                                    UI_Text("144 FPS", Vector2D(0, 0), optionsButtonTextSize), UI_Alignment::Center, 0, 0,
                                    UI_Color::Auto, UI_Color::DarkGreen),
                          Category::Screen));
        screenFPSLimit.push_back(144);

        posX += separationX;
        screenFPSLimitButtonIds.push_back(
            UI::AddButton(UI_Button(UI_Image::Template_Option_Button(Vector2D(posX, posY), Vector2D(buttonWidth, 30)),
                                    UI_Text("240 FPS", Vector2D(0, 0), optionsButtonTextSize), UI_Alignment::Center, 0, 0,
                                    UI_Color::Auto, UI_Color::DarkGreen),
                          Category::Screen));
        screenFPSLimit.push_back(240);

        posX = 200;
        posY += separationY + 5;

        // ------------------------------------------------------------------------------------------------
        // -------------------------------------------------- Graphics menu -------------------------------
        // ------------------------------------------------------------------------------------------------
        posX = 200;
        separationX = 102;
        posY = 200;
        separationY = 50;
        loadOptions();
    }

    void SettingsScene::loadOptions()
    {
        //         {
        //     _name = (Screen)
        //     resolutionX = <int>(1280)
        //     resolutionY = <int>(720)
        //     fullscreen = <bool>(false)
        //     fps = <int>(-1)
        //     option_resolution = <int>(2)
        //     option_mode = <int>(1)
        //     option_fps = <int>(0)
        // }
        File configFile = File();
        if (configFile.Load("Assets/Saves/System/GameConfig.txt"))
        {
            FileObject *screenSettings = configFile.GetObject("Screen");

            int resolutionOption = screenSettings->Get<int>("option_resolution");
            int modeOption = screenSettings->Get<int>("option_mode");
            int fpsOption = screenSettings->Get<int>("option_fps");

            selectedScreenResolution = resolutionOption;
            selectedScreenMode = modeOption;
            selectedFPSLimit = fpsOption;

            UI::GetButton(screenResolutionButtonIds[selectedScreenResolution]).Select();
            UI::GetButton(screenModeButtonIds[selectedScreenMode]).Select();
            UI::GetButton(screenFPSLimitButtonIds[selectedFPSLimit]).Select();
        }
    }

    void SettingsScene::saveOptions()
    {
        File configFile = File();
        if (configFile.Load("Assets/Saves/System/GameConfig.txt"))
        {
            FileObject *screenSettings = configFile.GetObject("Screen");

            screenSettings->Set("option_resolution", selectedScreenResolution);
            screenSettings->Set("option_mode", selectedScreenMode);
            screenSettings->Set("option_fps", selectedFPSLimit);
            screenSettings->Set("resolutionX", static_cast<int>(screenResolutions[selectedScreenResolution].getX()));
            screenSettings->Set("resolutionY", static_cast<int>(screenResolutions[selectedScreenResolution].getY()));
            screenSettings->Set("fullscreen", selectedScreenMode == 0);
            screenSettings->Set("fps", screenFPSLimit[selectedFPSLimit]);

            configFile.Save();
        }
    }

    void SettingsScene::update(float deltaTime [[maybe_unused]])
    {
        handleInput();
        soundSystem.update(entityManager);
    }

    void SettingsScene::handleInput()
    {
        UI_Button &screenBtn = UI::GetButton(screenButtonId);
        UI_Button &graphicsBtn = UI::GetButton(graphicsButtonId);
        UI_Button &inputBtn = UI::GetButton(inputButtonId);
        UI_Button &audioBtn = UI::GetButton(audioButtonId);
        UI_Button &accountBtn = UI::GetButton(accountButtonId);
        bool changed = false;
        const auto UnselectAll = [&]()
        {
            screenBtn.Unselect();
            graphicsBtn.Unselect();
            inputBtn.Unselect();
            audioBtn.Unselect();
            accountBtn.Unselect();
            UI::HideAllGroups();
            changed = true;
        };
        if (screenBtn.IsClicked())
        {
            UnselectAll();
            screenBtn.Select();
            selectedCategory = Category::Screen;
            UI::ShowGroup(selectedCategory);
        }
        if (graphicsBtn.IsClicked())
        {
            UnselectAll();
            graphicsBtn.Select();
            selectedCategory = Category::Graphics;
            UI::ShowGroup(selectedCategory);
        }

        if (inputBtn.IsClicked())
        {
            UnselectAll();
            inputBtn.Select();
            selectedCategory = Category::Input;
            UI::ShowGroup(selectedCategory);
        }
        if (audioBtn.IsClicked())
        {
            UnselectAll();
            audioBtn.Select();
            selectedCategory = Category::Audio;
            UI::ShowGroup(selectedCategory);
        }
        if (accountBtn.IsClicked())
        {
            UnselectAll();
            accountBtn.Select();
            selectedCategory = Category::Account;
            UI::ShowGroup(selectedCategory);
        }
        if (UI::GetButton(goBackButtonId).IsClicked())
        {
            changeToScene = SCENE_MENU; // Exit
            std::cout << "Exiting..." << std::endl;
        }
        if (UI::GetButton(applyButtonId).IsClicked())
        {
            applyOptions();
        }
        if (changed)
        {
            updateCategory();
        }
        switch (selectedCategory)
        {
        case Category::Screen:
            for (int i = 0; i < screenResolutionButtonIds.size(); i++)
            {
                if (UI::GetButton(screenResolutionButtonIds[i]).IsClicked())
                {
                    for (int j = 0; j < screenResolutionButtonIds.size(); j++)
                    {
                        UI::GetButton(screenResolutionButtonIds[j]).Unselect();
                    }
                    UI::GetButton(screenResolutionButtonIds[i]).Select();
                    selectedScreenResolution = i;
                    break;
                }
            }
            for (int i = 0; i < screenModeButtonIds.size(); i++)
            {
                if (UI::GetButton(screenModeButtonIds[i]).IsClicked())
                {
                    for (int j = 0; j < screenModeButtonIds.size(); j++)
                    {
                        UI::GetButton(screenModeButtonIds[j]).Unselect();
                    }
                    UI::GetButton(screenModeButtonIds[i]).Select();
                    selectedScreenMode = i;
                }
            }
            for (int i = 0; i < screenFPSLimitButtonIds.size(); i++)
            {
                if (UI::GetButton(screenFPSLimitButtonIds[i]).IsClicked())
                {
                    for (int j = 0; j < screenFPSLimitButtonIds.size(); j++)
                    {
                        UI::GetButton(screenFPSLimitButtonIds[j]).Unselect();
                    }
                    UI::GetButton(screenFPSLimitButtonIds[i]).Select();
                    selectedFPSLimit = i;
                    break;
                }
            }
            break;
        default:
            break;
        }
    }
    void SettingsScene::applyOptions()
    {
        switch (selectedScreenMode)
        {
        case 0:
            renderSystem.setFullScreen();
            UI::SetNewScreenSize();
            break;
        case 1:
        case 2:
            renderSystem.setWindowedScreen(screenResolutions[selectedScreenResolution].getX(),
                                                 screenResolutions[selectedScreenResolution].getY());
            UI::SetNewScreenSize();
            break;
        }
        saveOptions();
    }
    void SettingsScene::updateCategory() // TODO: Cargar valores de archivos/codigo
    {
        switch (selectedCategory)
        {
        case Category::Screen:

            break;
        default:
            break;
        }
    }

    void SettingsScene::render()
    {
        renderSystem.start_draw();

        renderMenu();

        renderSystem.end_draw();
    }

    void SettingsScene::renderMenu() { UI::Render(); }

    void SettingsScene::cleanup()
    {
        std::cout << "Cleaning up Settings Scene..." << std::endl;
        changeToScene = -1;
    }
} // namespace SCENE
