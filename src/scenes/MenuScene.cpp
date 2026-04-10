#include "MenuScene.hpp"
#include "../Global.hpp"
#include "../Network/NetworkManager.h"
#include "../UI/UI.hpp"
#include "GameScene.hpp"
#include "SceneIds.h"
#include <string>

extern Preferences preferences;

namespace SCENE
{

    MenuScene::MenuScene(AUDIO::FmodSoundEngine &se, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem)
        : Scene(renderSystem, inputSystem), entityManager(), soundEngine(se), soundSystem(soundEngine) {}

    void MenuScene::init()
    {
        std::cout << "=== Initializing Menu Scene ===" << std::endl;
        std::cout << "Use UP/DOWN arrows to navigate, ENTER to select" << std::endl;

        // Cargar configuración del servidor
        GameConfig::LoadServerConfig();
        File configFile = File();
        if (configFile.Load("Assets/Saves/System/GameConfig.txt"))
        {
            FileObject *screenSettings = configFile.GetObject("Screen");
            if (screenSettings->Get<bool>("fullscreen"))
            {
                renderSystem.setFullScreen();
            }
            else
            {
                renderSystem.setWindowedScreen(screenSettings->Get<int>("resolutionX"), screenSettings->Get<int>("resolutionY"));
            }
            UI::SetNewScreenSize();
        }

        // Crear entidad para música de menú
        musicEntity = entityManager.AddEntity();
        CMP::sound sound_cmp = CMP::sound{.sound_id = "menu_music", .volume = 0.6f, .loop = true, .is3d = false, .playOnStart = true};
        entityManager.sound_comp.Add(musicEntity, sound_cmp);
        initUI();
    }
    void MenuScene::initUI()
    {
        UI::Clear();
        UI::AddImage(UI_Image::Template_Background_Image("Assets/Images/MenuSceneImage.png"));
        UI::AddImage(UI_Image("Assets/Images/OverdriveLogoName.png", Vector2D(renderSystem.getReferenceWidth() / 2.f - 190, -50),
                              {400, 250}));
        singlePlayerButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("Assets/Images/MainMenuButton.png",
                                                              Vector2D(renderSystem.getReferenceWidth() / 2.f - 110, 300)),
                                    UI_Text("SINGLEPLAYER", Vector2D(0, 0), 20, UI_Color::White)));
        multiplayerButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("Assets/Images/MainMenuButton.png",
                                                              Vector2D(renderSystem.getReferenceWidth() / 2.f - 110, 350)),
                                    UI_Text("MULTIPLAYER", Vector2D(0, 0), 20, UI_Color::White)));
        settingsButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("Assets/Images/MainMenuButton.png",
                                                              Vector2D(renderSystem.getReferenceWidth() / 2.f - 110, 400)),
                                    UI_Text("SETTINGS", Vector2D(0, 0), 20, UI_Color::White)));
        configureServerButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("Assets/Images/MainMenuButton.png",
                                                              Vector2D(renderSystem.getReferenceWidth() / 2.f - 110, 450)),
                                    UI_Text(" CONFIG SERVER", Vector2D(0, 0), 20, UI_Color::White)));
        quitButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("Assets/Images/MainMenuButton.png",
                                                              Vector2D(renderSystem.getReferenceWidth() / 2.f - 110, 500)),
                                    UI_Text("QUIT", Vector2D(0, 0), 20, UI_Color::White)));
        // If player isn't registered show this submenu
        Vector2D center = {renderSystem.getReferenceWidth() / 2.f, renderSystem.getReferenceHeight() / 2.f};

        if (preferences.player.id == -1)
        {
            isRegistering = true;

            preferences.player.id = preferences.GenerateId();
            UI::AddImage(UI_Image::Template_Background(UI_Color(60, 60, 60, 200)), 10, false);
            UI::AddImage(UI_Image("", {center.getX() - 175, center.getY() - 100}, {350, 200}, UI_Color::Black_90), 10, false);
            UI::AddText(UI_Text("Create New Account", {center.getX() - 125, center.getY() - 80}, 25), 10, false);
            registerNameTextFieldId = UI::AddTextField(
                UI_TextField(UI_Image::Template_TextField({center.getX() - 125, center.getY() - 30}, {250, 30}, UI_Color::Black_80),
                             UI_Text("Enter Username...", {}, 16), UI_Alignment::Left, 0, 0, UI_Color::LightGray, 15),
                10, false);
            registerNameCountTextId = UI::AddText(UI_Text("0 / 15", {center.getX() + 120, center.getY() - 24}, 16, UI_Color::LightGray,
                                                          UI_Text_Mode::Default, UI_Text_Font::Standard, true),
                                                  10, false);
            UI::AddText(UI_Text("Player ID", {center.getX() - 100, center.getY() + 70}, 16, UI_Color::DarkGray), 10, false);
            UI::AddText(UI_Text(std::to_string(preferences.player.id), {center.getX() + 100, center.getY() + 70}, 16,
                                UI_Color::LightGray, UI_Text_Mode::Default, UI_Text_Font::Standard, true),
                        10, false);
            registerButtonId =
                UI::AddButton(UI_Button(UI_Image("", {center.getX() - 100, center.getY() + 20}, {200, 40}, UI_Color::Green),
                                        UI_Text("Create Account", {}, 20, UI_Color::Black)),
                              10, false);
        }
        else
        {
            Vector2D size = {renderSystem.getReferenceWidth() * 1.f, renderSystem.getReferenceHeight() * 1.f};
            int idLength = renderSystem.MeasureText("#" + std::to_string(preferences.player.id), 25);
            int nameLength = renderSystem.MeasureText(preferences.player.name, 25);

            changeNameMainButtonId = UI::AddButton(UI_Button(UI_Image("", {size.getX() - (nameLength + idLength + 5.f + 30), 10},
                                                                      {nameLength + idLength + 5.f + 20.f, 40}, UI_Color::Black_95),
                                                             UI_Text(), UI_Alignment::Center, 0, 0, UI_Color::Blue, UI_Color::Blue));
            UI::AddText(UI_Text(preferences.player.name, {size.getX() - idLength - 25, 19}, 25, UI_Color::White, UI_Text_Mode::Default,
                                UI_Text_Font::Standard, true));
            UI::AddText(
                UI_Text("#" + std::to_string(preferences.player.id), {size.getX() - idLength - 20, 19}, 25, UI_Color::LightGray));
        }

        UI::AddImage(UI_Image::Template_Background(UI_Color(60, 60, 60, 200)), 12, false);
        UI::AddImage(UI_Image("", {center.getX() - 175, center.getY() - 100}, {350, 200}, UI_Color::Black_90), 12, false);
        UI::AddText(UI_Text("Change Username", {center.getX() - 106, center.getY() - 80}, 25), 12, false);
        changeNameTextFieldId = UI::AddTextField(
            UI_TextField(UI_Image::Template_TextField({center.getX() - 125, center.getY() - 30}, {250, 30}, UI_Color::Black_80),
                         UI_Text("Enter New Username...", {}, 16), UI_Alignment::Left, 0, 0, UI_Color::LightGray, 15),
            12, false);
        changeNameCountTextId = UI::AddText(UI_Text("0 / 15", {center.getX() + 120, center.getY() - 24}, 16, UI_Color::LightGray,
                                                    UI_Text_Mode::Default, UI_Text_Font::Standard, true),
                                            12, false);
        UI::AddText(UI_Text("Player ID", {center.getX() - 100, center.getY() + 70}, 16, UI_Color::DarkGray), 12, false);
        UI::AddText(UI_Text(std::to_string(preferences.player.id), {center.getX() + 100, center.getY() + 70}, 16, UI_Color::LightGray,
                            UI_Text_Mode::Default, UI_Text_Font::Standard, true),
                    12, false);
        changeNameButtonId =
            UI::AddButton(UI_Button(UI_Image("", {center.getX() - 100, center.getY() + 20}, {100, 40}, UI_Color::Green),
                                    UI_Text("Change", {}, 20, UI_Color::Black)),
                          12, false);
        UI::HideGroup(12);
        changeNameCancelButtonId = UI::AddButton(UI_Button(UI_Image("", {center.getX(), center.getY() + 20}, {100, 40}, UI_Color::Red),
                                                           UI_Text("Cancel", {}, 20, UI_Color::White)),
                                                 12, false);
        UI::HideGroup(12);

        // Diálogo de configuración del servidor (grupo 13)
        UI::AddImage(UI_Image::Template_Background(UI_Color(60, 60, 60, 200)), 13, false);
        UI::AddImage(UI_Image("", {center.getX() - 200, center.getY() - 150}, {400, 300}, UI_Color::Black_90), 13, false);
        UI::AddText(UI_Text("Configure Server", {center.getX() - 100, center.getY() - 130}, 25), 13, false);

        // Campo para IP del servidor
        UI::AddText(UI_Text("Server IP:", {center.getX() - 180, center.getY() - 80}, 20, UI_Color::White), 13, false);
        serverIPTextFieldId = UI::AddTextField(
            UI_TextField(UI_Image::Template_TextField({center.getX() - 180, center.getY() - 50}, {360, 30}, UI_Color::Black_80),
                         UI_Text(GameConfig::serverIP, {}, 18), UI_Alignment::Left, 0, 0, UI_Color::LightGray, 50),
            13, false);

        // Campo para puerto del servidor
        UI::AddText(UI_Text("Port:", {center.getX() - 180, center.getY() - 10}, 20, UI_Color::White), 13, false);
        serverPortTextFieldId = UI::AddTextField(
            UI_TextField(UI_Image::Template_TextField({center.getX() - 180, center.getY() + 20}, {100, 30}, UI_Color::Black_80),
                         UI_Text(std::to_string(GameConfig::serverPort), {}, 18), UI_Alignment::Left, 0, 0, UI_Color::LightGray, 5),
            13, false);

        // Texto de estado
        serverConfigStatusTextId =
            UI::AddText(UI_Text("Current: " + GameConfig::serverIP + ":" + std::to_string(GameConfig::serverPort),
                                {center.getX() - 180, center.getY() + 60}, 16, UI_Color::LightGray),
                        13, false);

        // Botones
        testConnectionButtonId =
            UI::AddButton(UI_Button(UI_Image("", {center.getX() - 180, center.getY() + 90}, {140, 35}, UI_Color::Blue),
                                    UI_Text(" Test Connection", {}, 16, UI_Color::White)),
                          13, false);

        saveServerConfigButtonId =
            UI::AddButton(UI_Button(UI_Image("", {center.getX() - 30, center.getY() + 90}, {100, 35}, UI_Color::Green),
                                    UI_Text("Save", {}, 18, UI_Color::Black)),
                          13, false);

        cancelServerConfigButtonId =
            UI::AddButton(UI_Button(UI_Image("", {center.getX() + 80, center.getY() + 90}, {100, 35}, UI_Color::Red),
                                    UI_Text("Cancel", {}, 18, UI_Color::White)),
                          13, false);

        UI::HideGroup(13);
    }

    void MenuScene::update(float deltaTime [[maybe_unused]])
    {
        handleInput();
        soundSystem.update(entityManager);
    }

    void MenuScene::handleInput()
    {
        if (isRegistering)
        {
            auto &registerTextField = UI::GetTextField(registerNameTextFieldId);
            auto &registerNameCountText = UI::GetText(registerNameCountTextId);
            if (registerTextField.label.text.size() < 3)
            {
                registerNameCountText.color = UI_Color::Red;
            }
            else
            {
                registerNameCountText.color = UI_Color::Green;
            }
            registerNameCountText.text =
                std::to_string(registerTextField.label.text.size()) + " / " + std::to_string(registerTextField.charLimit);
            registerNameCountText.Update();
            if (UI::GetButton(registerButtonId).IsClicked())
            {
                if (registerTextField.label.text.size() < 3)
                {
                    registerTextField.Select();
                }
                else
                {
                    preferences.player.name = registerTextField.label.text;
                    preferences.Save();
                    // TODO: Implementar registro de jugador usando NetworkManager
                    // NetworkManager::SendPlayerRegister(preferences.player.id, preferences.player.name);
                    changeToScene = SCENE_MENU;
                }
            }
            return;
        }
        if (UI::GetButton(changeNameMainButtonId).IsClicked())
        {
            isChangingName = true;
            UI::GetButton(changeNameMainButtonId).Select();
            UI::ShowGroup(12);
        }
        if (isChangingName)
        {
            auto &changeTextField = UI::GetTextField(changeNameTextFieldId);
            auto &changeNameCountText = UI::GetText(changeNameCountTextId);
            if (changeTextField.label.text.size() < 3)
            {
                changeNameCountText.color = UI_Color::Red;
            }
            else
            {
                changeNameCountText.color = UI_Color::Green;
            }
            changeNameCountText.text =
                std::to_string(changeTextField.label.text.size()) + " / " + std::to_string(changeTextField.charLimit);
            changeNameCountText.Update();
            if (UI::GetButton(changeNameButtonId).IsClicked())
            {
                if (changeTextField.label.text.size() < 3)
                {
                    changeTextField.Select();
                }
                else
                {
                    preferences.player.name = changeTextField.label.text;
                    preferences.Save();
                    changeToScene = SCENE_MENU;
                }
            }
            if (UI::GetButton(changeNameCancelButtonId).IsClicked())
            {
                changeTextField.label.text = "";
                changeTextField.label.Update();
                isChangingName = false;
                UI::GetButton(changeNameMainButtonId).Unselect();
                UI::HideGroup(12);
            }
            return;
        }
        if (UI::GetButton(singlePlayerButtonId).IsClicked())
        {
            // Sonido de selección
            Entity *sfxEntity = entityManager.AddEntity();
            CMP::sound sound_cmp = CMP::sound{.sound_id = "sfx_confirm", .volume = 2.0f, .is3d = false, .playOnStart = true};
            entityManager.sound_comp.Add(sfxEntity, sound_cmp);
            GameConfig::mode = GameMode::Singleplayer;
            GameConfig::isHost = false;
            changeToScene = SCENE_GAME_OPTIONS;
            return;
        }

        if (UI::GetButton(multiplayerButtonId).IsClicked())
        {
            // Sonido de selección
            Entity *sfxEntity = entityManager.AddEntity();
            CMP::sound sound_cmp = CMP::sound{.sound_id = "sfx_confirm", .volume = 2.0f, .is3d = false, .playOnStart = true};
            entityManager.sound_comp.Add(sfxEntity, sound_cmp);

            GameConfig::mode = GameMode::Multiplayer;
            GameConfig::isHost = true;
            changeToScene = SCENE_LOBBIES_LIST;
            return;
        }

        if (UI::GetButton(settingsButtonId).IsClicked())
        {
            changeToScene = SCENE_SETTINGS;
            return;
        }

        if (UI::GetButton(configureServerButtonId).IsClicked())
        {
            isConfiguringServer = true;
            std::cout << "[MenuScene DEBUG] Showing server config dialog (group 13)" << std::endl;
            std::cout << "[MenuScene DEBUG] isConfiguringServer set to TRUE" << std::endl;
            UI::ShowGroup(13);
            // NO hacer return aquí - dejar que el flujo continúe
            // para que el siguiente if (isConfiguringServer) se ejecute
        }

        if (isConfiguringServer)
        {
            auto &ipTextField = UI::GetTextField(serverIPTextFieldId);
            auto &portTextField = UI::GetTextField(serverPortTextFieldId);
            auto &statusText = UI::GetText(serverConfigStatusTextId);

            // Depuración: verificar que podemos acceder al botón
            static bool debugPrinted = false;
            if (!debugPrinted)
            {
                std::cout << "[MenuScene DEBUG] In server config dialog" << std::endl;
                std::cout << "[MenuScene DEBUG] Button IDs - Save: " << saveServerConfigButtonId
                          << ", Cancel: " << cancelServerConfigButtonId << ", Test: " << testConnectionButtonId << std::endl;
                debugPrinted = true;
            }

            // Actualizar texto de estado
            statusText.text = "Current: " + ipTextField.label.text + ":" + portTextField.label.text;
            statusText.Update();

            if (UI::GetButton(testConnectionButtonId).IsClicked())
            {
                // Probar conexión
                std::string testIP = ipTextField.label.text;
                int testPort = 7777;
                try
                {
                    testPort = std::stoi(portTextField.label.text);
                }
                catch (...)
                {
                    testPort = GameConfig::DEFAULT_SERVER_PORT;
                }

                std::cout << "[MenuScene] Testing connection to " << testIP << ":" << testPort << std::endl;

                // Cambiar color del texto de estado
                statusText.text = "Testing connection to " + testIP + ":" + std::to_string(testPort) + "...";
                statusText.color = UI_Color::Yellow;
                statusText.Update();

                // Nota: En una implementación real, aquí se llamaría a NetworkManager::TestConnection()
                // Por ahora solo simulamos una prueba
                statusText.text = "Connection test not implemented yet (simulated success)";
                statusText.color = UI_Color::Green;
                statusText.Update();
            }

            if (UI::GetButton(saveServerConfigButtonId).IsClicked())
            {
                std::cout << "[MenuScene DEBUG] Save button clicked!" << std::endl;
                std::cout << "[MenuScene DEBUG] Current IP field: " << ipTextField.label.text << std::endl;
                std::cout << "[MenuScene DEBUG] Current Port field: " << portTextField.label.text << std::endl;

                // Guardar configuración
                GameConfig::serverIP = ipTextField.label.text;
                try
                {
                    GameConfig::serverPort = std::stoi(portTextField.label.text);
                }
                catch (...)
                {
                    GameConfig::serverPort = GameConfig::DEFAULT_SERVER_PORT;
                    std::cout << "[MenuScene DEBUG] Invalid port, using default: " << GameConfig::DEFAULT_SERVER_PORT << std::endl;
                }

                GameConfig::SaveServerConfig();

                std::cout << "[MenuScene] Server configuration saved: " << GameConfig::serverIP << ":" << GameConfig::serverPort
                          << std::endl;

                // Actualizar campos de texto con los nuevos valores guardados
                ipTextField.label.text = GameConfig::serverIP;
                portTextField.label.text = std::to_string(GameConfig::serverPort);
                ipTextField.label.Update();
                portTextField.label.Update();

                // Actualizar texto de estado
                statusText.text = "Saved: " + GameConfig::serverIP + ":" + std::to_string(GameConfig::serverPort);
                statusText.color = UI_Color::Green;
                statusText.Update();

                return;
            }

            if (UI::GetButton(cancelServerConfigButtonId).IsClicked())
            {
                // Restaurar valores originales
                ipTextField.label.text = GameConfig::serverIP;
                portTextField.label.text = std::to_string(GameConfig::serverPort);
                ipTextField.label.Update();
                portTextField.label.Update();

                // Cerrar diálogo
                isConfiguringServer = false;
                UI::HideGroup(13);
                return;
            }

            return;
        }

        if (UI::GetButton(quitButtonId).IsClicked())
        {
            changeToScene = -2; // Exit
            std::cout << "Exiting..." << std::endl;
        }
    }

    void MenuScene::render()
    {
        renderSystem.start_draw();

        UI::Render();
        // renderMenu();

        renderSystem.end_draw();
    }

    void MenuScene::renderMenu()
    {
        const int screenWidth = renderSystem.getReferenceWidth();
        const int screenHeight = renderSystem.getReferenceHeight();

        // Título
        // constexpr const char *title = "WAYPOINTS ECS DEMO";
        // renderSystemStatic.DrawTextHUD(title, screenWidth / 2 - renderSystemStatic.MeasureTextHUD(title, 40) / 2, 100, 40,
        // 0x505050FF);

        // Opciones del menú (actualizadas para reflejar el nuevo menú simplificado)
        const char *options[] = {"SINGLEPLAYER", "MULTIPLAYER", "SETTINGS", "EXIT"};

        const int optionHeight = 50;
        const int startY = screenHeight / 2 - (totalOptions * optionHeight) / 2;

        for (int i = 0; i < totalOptions; i++)
        {
            int color = (i == selectedOption) ? 0xE62937FF : 0x505050FF;
            int y = startY + i * optionHeight;

            renderSystem.DrawTextHUD(options[i], screenWidth / 2 - renderSystem.MeasureTextHUD(options[i], 30) / 2, y, 30,
                                           color);

            // Indicador de selección
            if (i == selectedOption)
            {
                renderSystem.DrawTextHUD(">", screenWidth / 2 - renderSystem.MeasureTextHUD(options[i], 30) / 2 - 40, y,
                                               30, 0xE62937FF);
                renderSystem.DrawTextHUD("<", screenWidth / 2 + renderSystem.MeasureTextHUD(options[i], 30) / 2 + 20, y,
                                               30, 0xE62937FF);
            }
        }

        // Instrucciones
        constexpr const char *controls = "Use UP/DOWN arrows to navigate, ENTER to select";
        renderSystem.DrawTextHUD(controls, screenWidth / 2 - renderSystem.MeasureTextHUD(controls, 20) / 2,
                                       screenHeight - 100, 20, 0x828282FF);
        constexpr const char *esc_text = "Press ESC to exit";
        renderSystem.DrawTextHUD(esc_text, screenWidth / 2 - renderSystem.MeasureTextHUD(esc_text, 20) / 2,
                                       screenHeight - 70, 20, 0x828282FF);
    }

    void MenuScene::cleanup()
    {
        std::cout << "Cleaning up Menu Scene..." << std::endl;

        // Detener música del menú
        if (musicEntity && musicEntity->HasComponent<CMP::sound>())
        {
            entityManager.sound_comp.Get(musicEntity)->state = CMP::SoundState::Stop;
            soundSystem.update(entityManager); // Aplicar el stop inmediatamente
        }
        isChangingName = isRegistering = false;
        changeToScene = -1;
    }
} // namespace SCENE
