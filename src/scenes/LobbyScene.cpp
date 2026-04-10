#include "LobbyScene.hpp"
#include "../FilesSystem/FilesManager.hpp"
#include "../Network/API/API.hpp"
#include "../Network/API/MessageCodes.hpp"
#include "../Network/NetworkManager.h"
#include "../UI/UI.hpp"
#include "SceneIds.h"
#include <string>
#include <vector>

extern Preferences preferences;

namespace SCENE
{

    LobbyScene::LobbyScene(AUDIO::FmodSoundEngine &se, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem)
        : Scene(renderSystem, inputSystem), entityManager(), soundEngine(se), soundSystem(soundEngine) {}

    void LobbyScene::init()
    {
        std::cout << "=== Initializing Lobby Scene ===" << std::endl;

        // Crear entidad para música de menú
        musicEntity = entityManager.AddEntity();
        CMP::sound sound_cmp = CMP::sound{.sound_id = "menu_music", .volume = 0.6f, .loop = true, .is3d = false, .playOnStart = true};
        entityManager.sound_comp.Add(musicEntity, sound_cmp);
        playerId = preferences.player.id;
        isHost = preferences.isHost;
        lobbyId = preferences.lobbyId;
        initUI();
        // Self
        AddPlayer(preferences.player.name, preferences.player.id, preferences.isHost);

        // Other players, remove when server works
        // AddPlayer("Hao", 666, false);
        // AddPlayer("Shaowei", 777, false);
        // AddPlayer("Luca", 888, false);
    }
    void LobbyScene::initUI()
    {
        UI::Clear();
        lobbyNameTextId = UI::AddText(UI_Text(preferences.lobbyName, Vector2D(25, 25), 27, UI_Color::White));
        UI::AddImage(UI_Image::Template_Background(UI_Color::Black_95));
        UI::AddImage(UI_Image("", {10, 10}, {400, 700}, UI_Color::Black_90));
        UI::AddImage(UI_Image("", {420, 10}, {850, 200}, UI_Color::Black_90));
        UI::AddImage(UI_Image("", {420, 220}, {850, 490}, UI_Color::Black_90));

        UI::AddText(UI_Text("Game Settings", Vector2D(435, 25), 25, UI_Color::LightGray));

        UI::AddText(UI_Text("Circuit Style", Vector2D(440, 80), 20, UI_Color::LightGray));

        select_Procedural_ButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", {600, 80}, {98, 25}, UI_Color::DarkGreen),
                                    UI_Text("Procedural", {}, 17), UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Green));
        select_Prebuild_ButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", {700, 80}, {98, 25}, UI_Color::DarkGreen),
                                    UI_Text("Prebuilt", {}, 17), UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Green));
        select_Community_ButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", {800, 80}, {98, 25}, UI_Color::DarkGreen),
                                    UI_Text("Community", {}, 17), UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Green));

        UI::AddText(UI_Text("Laps Count", Vector2D(440, 120), 20, UI_Color::LightGray));

        select_Laps1_ButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", {600, 120}, {28, 25}, UI_Color::DarkBlue), UI_Text("1", {}, 17),
                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Blue));
        select_Laps2_ButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", {630, 120}, {28, 25}, UI_Color::DarkBlue), UI_Text("2", {}, 17),
                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Blue));
        select_Laps3_ButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", {660, 120}, {28, 25}, UI_Color::DarkBlue), UI_Text("3", {}, 17),
                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Blue));
        select_Laps4_ButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", {690, 120}, {28, 25}, UI_Color::DarkBlue), UI_Text("4", {}, 17),
                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Blue));
        select_Laps5_ButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", {720, 120}, {28, 25}, UI_Color::DarkBlue), UI_Text("5", {}, 17),
                                    UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Blue));

        UI::AddText(UI_Text("Circuit Size", Vector2D(440, 160), 20, UI_Color::LightGray));

        select_Small_ButtonId = UI::AddButton(UI_Button(UI_Image::Template_Button("", {600, 160}, {98, 25}, UI_Color::DarkYellow),
                                                        UI_Text("Small", {}, 17, UI_Color::Black_85), UI_Alignment::Center, 0, 0,
                                                        UI_Color::Auto, UI_Color::Yellow));
        select_Normal_ButtonId = UI::AddButton(UI_Button(UI_Image::Template_Button("", {700, 160}, {98, 25}, UI_Color::DarkYellow),
                                                         UI_Text("Normal", {}, 17, UI_Color::Black_85), UI_Alignment::Center, 0, 0,
                                                         UI_Color::Auto, UI_Color::Yellow));
        select_Large_ButtonId = UI::AddButton(UI_Button(UI_Image::Template_Button("", {800, 160}, {98, 25}, UI_Color::DarkYellow),
                                                        UI_Text("Large", {}, 17, UI_Color::Black_85), UI_Alignment::Center, 0, 0,
                                                        UI_Color::Auto, UI_Color::Yellow));
        if (isHost)
        {
            startGameButtonId = UI::AddButton(
                UI_Button(UI_Image::Template_Button("", {1110, 170}, {150, 30}, UI_Color::Green), UI_Text("Start Game", {}, 25)));
        }
        else
        {
            startGameButtonId = -1;
        }

        exitLobbyButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("", {1180, 25}, {80, 25}, UI_Color::Red), UI_Text("Exit", {}, 22)));

        UI::AddText(UI_Text("LIVE CHAT", Vector2D(425, 225), 20, UI_Color::LightGray));
        UI::AddImage(UI_Image("", {425, 255}, {840, 450}, UI_Color::Black_85));
        chatTextId = UI::AddText(UI_Text("[System] Lobby is online!", Vector2D(430, 270), 15, UI_Color::White));
        UI::GetText(chatTextId).text += '\n';
        chatTextFieldId =
            UI::AddTextField(UI_TextField(UI_Image::Template_TextField({430, 670}, {830, 30}, UI_Color::Black_80),
                                          UI_Text("Type here...", {}, 16), UI_Alignment::Left, 0, 0, UI_Color::LightGray, 100));
        // Report Menu
        Vector2D center = {renderSystem.getReferenceWidth() / 2.f, renderSystem.getReferenceHeight() / 2.f};
        Vector2D corner = {center.getX() - 150, center.getY() - 200};
        float y = 80, colorStep = 0;
        float ySeparation = 50;
        int colorStepAmount = 30;
        UI_Color hideReportMenuButtonColor = UI_Color(32, 32, 32, 128);
        hideReportMenuButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Background(hideReportMenuButtonColor), UI_Text(), UI_Alignment::Center, 0, 0,
                                    hideReportMenuButtonColor, hideReportMenuButtonColor),
                          4, false);
        UI::AddImage(UI_Image("", corner, {300, 400}, UI_Color::Black_90), 4, false);
        UI::AddText(UI_Text("Report Player", {center.getX() - 90, center.getY() - 180}, 25), 4, false);
        UI::AddButton(UI_Button(UI_Image::Template_Button("", {center.getX() - 100, corner.getY() + y}, {200, 30},
                                                          UI_Color(255 - colorStep, 0, 0)),
                                UI_Text("Cheating / Scripting", {}, 18)),
                      4, false);
        y += ySeparation;
        colorStep += colorStepAmount;
        UI::AddButton(UI_Button(UI_Image::Template_Button("", {center.getX() - 100, corner.getY() + y}, {200, 30},
                                                          UI_Color(255 - colorStep, 0, 0)),
                                UI_Text("Griefing", {}, 18)),
                      4, false);
        y += ySeparation;
        colorStep += colorStepAmount;
        UI::AddButton(UI_Button(UI_Image::Template_Button("", {center.getX() - 100, corner.getY() + y}, {200, 30},
                                                          UI_Color(255 - colorStep, 0, 0)),
                                UI_Text("Toxic Behavior", {}, 18)),
                      4, false);
        y += ySeparation;
        colorStep += colorStepAmount;
        UI::AddButton(UI_Button(UI_Image::Template_Button("", {center.getX() - 100, corner.getY() + y}, {200, 30},
                                                          UI_Color(255 - colorStep, 0, 0)),
                                UI_Text("Spamming", {}, 18)),
                      4, false);
        y += ySeparation;
        colorStep += colorStepAmount;
        UI::AddButton(UI_Button(UI_Image::Template_Button("", {center.getX() - 100, corner.getY() + y}, {200, 30},
                                                          UI_Color(255 - colorStep, 0, 0)),
                                UI_Text("Teaming", {}, 18)),
                      4, false);
        y += ySeparation;
        colorStep += colorStepAmount;
        UI::AddButton(UI_Button(UI_Image::Template_Button("", {center.getX() - 100, corner.getY() + y}, {200, 30},
                                                          UI_Color(255 - colorStep, 0, 0)),
                                UI_Text("AFK / Inactive", {}, 18)),
                      4, false);
        y += ySeparation;
        colorStep += colorStepAmount;
        UI::HideGroup(4);
        UpdateSettings();
    }

    void LobbyScene::update(float deltaTime [[maybe_unused]])
    {
        // Actualizar NetworkManager para recibir actualizaciones de sala
        NetworkManager::GetInstance().Update(deltaTime);

        // Verificar si el juego ha comenzado (para TODOS los jugadores)
        auto &roomUpdate = NetworkManager::GetInstance().GetRoomUpdate();
        if (roomUpdate.roomInfo.isInGame && roomUpdate.roomInfo.roomId != 0)
        {
            std::cout << "[LOBBYSCENE] *** GAME STARTED DETECTED! ***\n";
            std::cout << "[LOBBYSCENE]   RoomID: " << roomUpdate.roomInfo.roomId << "\n";
            std::cout << "[LOBBYSCENE]   isHost: " << (isHost ? "Yes" : "No") << "\n";

            // Guardar seed del mapa desde roomInfo (si está disponible)
            // Nota: Necesitamos que NetRoomInfo tenga mapSeed
            // Por ahora, si es cliente, usar seed del host
            if (!isHost)
            {
                // En una implementación completa, roomUpdate.roomInfo.mapSeed contendría la seed
                // Por ahora, asumimos que GameConfig::mapSeed ya fue establecida por el servidor
                std::cout << "[LOBBYSCENE] Using map seed from server: " << GameConfig::mapSeed << "\n";
            }

            std::cout << "[LOBBYSCENE]   Changing to SCENE_GAME...\n";
            changeToScene = SCENE_GAME;
            return;
        }

        handleInput();
        ReceiveChats();
        soundSystem.update(entityManager);
    }

    void LobbyScene::handleInput()
    {
        int index = 0;
        if (UI::GetButton(hideReportMenuButtonId).IsClicked())
        {
            UI::HideGroup(4);
        }
        for (auto &slot : playersData)
        {
            auto &mainBtn = UI::GetButton(slot.mainButtonId);
            if (slot.playerId == playerId)
            {
                index++;
                continue;
            }
            if (mainBtn.IsHovered())
            {
                if (isHost)
                {
                    auto &banButton = UI::GetButton(slot.banButtonId);
                    banButton.Enable();
                    if (banButton.IsClicked())
                    {
                        // KICK PLAYER
                        // TODO: Implementar kick usando NetworkManager
                        // NetworkManager::SendLobbyBan(slot.playerId);
                        RemovePlayer(index);
                        UpdatePlayersList();
                        return;
                    }
                }
                // if (slot.playerId != playerId)
                //{
                UI::GetText(slot.pointsTextId).Disable();
                UI::GetText(slot.pointsStaticTextId).Disable();
                auto &reportBtn = UI::GetButton(slot.reportButtonId);
                reportBtn.Enable();

                if (reportBtn.IsClicked())
                {
                    // REPORT PLAYER
                    UI::ShowGroup(4);
                }
                //}
            }
            else
            {
                UI::GetText(slot.pointsTextId).Enable();
                UI::GetText(slot.pointsStaticTextId).Enable();
                if (isHost)
                {
                    UI::GetButton(slot.banButtonId).Disable();
                }
                UI::GetButton(slot.reportButtonId).Disable();
            }
            index++;
        }
        if (UI::GetTextField(chatTextFieldId).IsSubmitted())
        {
            auto &textField = UI::GetTextField(chatTextFieldId);
            // TODO: Implementar envío de chat usando NetworkManager
            // NetworkManager::SendLobbyChat(textField.label.text);
            API::Send(MessageCode::LobbyChatSend,
                      std::to_string(playerId) + "|" + std::to_string(lobbyId) + "|" + textField.label.text);
            if (GameConfig::mode == GameMode::Singleplayer)
            {
                AddChat(playerId, textField.label.text);
            }
            textField.label.text = "";
            textField.label.Update();
            textField.Select();
        }
        if (UI::GetButton(exitLobbyButtonId).IsClicked())
        {
            changeToScene = SCENE_LOBBIES_LIST;
            return;
        }
        if (isHost)
        {
            if (SettingsHandleInput())
            {
                UpdateSettings();
            }
            if (UI::GetButton(startGameButtonId).IsClicked()) // ({code}|{playerId}|{lobbyId})
            {
                std::cout << "[LOBBYSCENE] Host clicked Start Game button\n";

                // Generar seed determinista para el mapa
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_int_distribution<uint32_t> dist(1, 0xFFFFFFFF);
                uint32_t mapSeed = dist(gen);

                // Convertir CircuitSize a mapId (0-8)
                int mapId = 0;
                switch (selected_CircuitSize)
                {
                case CircuitSize::Small:
                {
                    std::uniform_int_distribution<int> smallDist(0, 2);
                    mapId = smallDist(gen);
                    break;
                }
                case CircuitSize::Normal:
                {
                    std::uniform_int_distribution<int> normalDist(3, 5);
                    mapId = normalDist(gen);
                    break;
                }
                case CircuitSize::Large:
                {
                    std::uniform_int_distribution<int> largeDist(6, 8);
                    mapId = largeDist(gen);
                    break;
                }
                }

                // Guardar seed, vueltas y mapId seleccionados en GameConfig
                GameConfig::mapSeed = mapSeed;
                GameConfig::raceLapCount = selected_LapCount;
                GameConfig::mapId = mapId;

                std::cout << "[LOBBYSCENE] Generated map seed: " << mapSeed << "\n";
                std::cout << "[LOBBYSCENE] Selected lap count: " << GameConfig::raceLapCount << "\n";
                std::cout << "[LOBBYSCENE] Selected map ID: " << mapId << " (CircuitSize: " << static_cast<int>(selected_CircuitSize)
                          << ")\n";
                std::cout << "[LOBBYSCENE] Calling NetworkManager::StartGame()...\n";

                // Usar NetworkManager para notificar al servidor que inicie el juego
                NetworkManager::GetInstance().StartGame();

                std::cout << "[LOBBYSCENE] StartGame() called. Waiting for server confirmation...\n";
                // NO cambiar a SCENE_GAME inmediatamente
                // El cambio se hará cuando recibamos roomUpdate.roomInfo.isInGame == true
                return;
            }
        }
    }
    bool LobbyScene::SettingsHandleInput()
    {
        UI_Button *activeButton = &UI::GetButton(select_Procedural_ButtonId);
        if (activeButton->IsClicked())
        {
            selected_CircuitStyle = CircuitStyle::Procedural;
            return true;
        }

        activeButton = &UI::GetButton(select_Prebuild_ButtonId);
        if (activeButton->IsClicked())
        {
            selected_CircuitStyle = CircuitStyle::Prebuilt;
            return true;
        }

        activeButton = &UI::GetButton(select_Community_ButtonId);
        if (activeButton->IsClicked())
        {
            selected_CircuitStyle = CircuitStyle::Community;
            return true;
        }

        activeButton = &UI::GetButton(select_Laps1_ButtonId);
        if (activeButton->IsClicked())
        {
            selected_LapCount = 1;
            return true;
        }

        activeButton = &UI::GetButton(select_Laps2_ButtonId);
        if (activeButton->IsClicked())
        {
            selected_LapCount = 2;
            return true;
        }

        activeButton = &UI::GetButton(select_Laps3_ButtonId);
        if (activeButton->IsClicked())
        {
            selected_LapCount = 3;
            return true;
        }

        activeButton = &UI::GetButton(select_Laps4_ButtonId);
        if (activeButton->IsClicked())
        {
            selected_LapCount = 4;
            return true;
        }

        activeButton = &UI::GetButton(select_Laps5_ButtonId);
        if (activeButton->IsClicked())
        {
            selected_LapCount = 5;
            return true;
        }

        activeButton = &UI::GetButton(select_Small_ButtonId);
        if (activeButton->IsClicked())
        {
            selected_CircuitSize = CircuitSize::Small;
            return true;
        }

        activeButton = &UI::GetButton(select_Normal_ButtonId);
        if (activeButton->IsClicked())
        {
            selected_CircuitSize = CircuitSize::Normal;
            return true;
        }

        activeButton = &UI::GetButton(select_Large_ButtonId);
        if (activeButton->IsClicked())
        {
            selected_CircuitSize = CircuitSize::Large;
            return true;
        }
        return false;
    }
    void LobbyScene::UpdateSettings()
    {
        UI_Button *activeButton = &UI::GetButton(select_Procedural_ButtonId);
        if (selected_CircuitStyle == CircuitStyle::Procedural)
        {
            activeButton->Select();
            activeButton->label.color = UI_Color::White;
        }
        else
        {
            activeButton->Unselect();
            activeButton->label.color = UI_Color::Black_85;
        }
        activeButton->label.Update();

        activeButton = &UI::GetButton(select_Prebuild_ButtonId);
        if (selected_CircuitStyle == CircuitStyle::Prebuilt)
        {
            activeButton->Select();
            activeButton->label.color = UI_Color::White;
        }
        else
        {
            activeButton->Unselect();
            activeButton->label.color = UI_Color::Black_85;
        }
        activeButton->label.Update();

        activeButton = &UI::GetButton(select_Community_ButtonId);
        if (selected_CircuitStyle == CircuitStyle::Community)
        {
            activeButton->Select();
            activeButton->label.color = UI_Color::White;
        }
        else
        {
            activeButton->Unselect();
            activeButton->label.color = UI_Color::Black_85;
        }
        activeButton->label.Update();

        activeButton = &UI::GetButton(select_Laps1_ButtonId);
        if (selected_LapCount == 1)
        {
            activeButton->Select();
            activeButton->label.color = UI_Color::White;
        }
        else
        {
            activeButton->Unselect();
            activeButton->label.color = UI_Color::Black_85;
        }
        activeButton->label.Update();

        activeButton = &UI::GetButton(select_Laps2_ButtonId);
        if (selected_LapCount == 2)
        {
            activeButton->Select();
            activeButton->label.color = UI_Color::White;
        }
        else
        {
            activeButton->Unselect();
            activeButton->label.color = UI_Color::Black_85;
        }
        activeButton->label.Update();

        activeButton = &UI::GetButton(select_Laps3_ButtonId);
        if (selected_LapCount == 3)
        {
            activeButton->Select();
            activeButton->label.color = UI_Color::White;
        }
        else
        {
            activeButton->Unselect();
            activeButton->label.color = UI_Color::Black_85;
        }
        activeButton->label.Update();

        activeButton = &UI::GetButton(select_Laps4_ButtonId);
        if (selected_LapCount == 4)
        {
            activeButton->Select();
            activeButton->label.color = UI_Color::White;
        }
        else
        {
            activeButton->Unselect();
            activeButton->label.color = UI_Color::Black_85;
        }
        activeButton->label.Update();

        activeButton = &UI::GetButton(select_Laps5_ButtonId);
        if (selected_LapCount == 5)
        {
            activeButton->Select();
            activeButton->label.color = UI_Color::White;
        }
        else
        {
            activeButton->Unselect();
            activeButton->label.color = UI_Color::Black_85;
        }
        activeButton->label.Update();

        activeButton = &UI::GetButton(select_Small_ButtonId);
        if (selected_CircuitSize == CircuitSize::Small)
        {
            activeButton->Select();
        }
        else
        {
            activeButton->Unselect();
        }

        activeButton = &UI::GetButton(select_Normal_ButtonId);
        if (selected_CircuitSize == CircuitSize::Normal)
        {
            activeButton->Select();
        }
        else
        {
            activeButton->Unselect();
        }

        activeButton = &UI::GetButton(select_Large_ButtonId);
        if (selected_CircuitSize == CircuitSize::Large)
        {
            activeButton->Select();
        }
        else
        {
            activeButton->Unselect();
        }
    }

    void LobbyScene::ReceiveChats()
    {
        // TODO: Implementar recepción de mensajes usando NetworkManager
        // std::vector<NetworkManager::ReceivedMessage> messages = NetworkManager::Receive();
        // for (auto &message : messages)
        // {
        //     if (message.GetCode() == NetworkManager::MessageCode::LobbyChatReceive)
        //     {
        //         int senderId = message.Get<int>(1);
        //         std::string chat = message.Get<std::string>(2);
        //         AddChat(senderId, chat);
        //     }
        //     if (message.GetCode() == NetworkManager::MessageCode::LobbySettings)
        //     {
        //         int circuitStyle = message.Get<int>(1);
        //         int circuitLaps = message.Get<int>(2);
        //         int circuitSize = message.Get<int>(3);
        //         selected_CircuitStyle = static_cast<CircuitStyle>(circuitStyle);
        //         selected_LapCount = circuitLaps;
        //         selected_CircuitSize = static_cast<CircuitSize>(circuitSize);
        //         UpdateSettings();
        //     }
        // }
    }

    void LobbyScene::AddChat(int playerId, const std::string &message)
    {
        UI_Text &chat = UI::GetText(chatTextId);
        int playerIndex = 0;
        for (int i = 0; i < playersData.size(); i++)
        {
            if (playersData[i].playerId == playerId)
            {
                playerIndex = i;
                break;
            }
        }
        int linesCount = 0;
        for (char c : chat.text)
        {
            if (c == '\n')
                linesCount++;
        }

        if (linesCount + 1 > chatMaxLines)
        {
            size_t pos = chat.text.find('\n');
            if (pos != std::string::npos)
            {
                chat.text.erase(0, pos + 1);
            }
            else
            {
                chat.text.clear();
            }
        }
        chat.text += "[" + playersData[playerIndex].playerName + "] " + message + "\n";
        chat.Update();
    }

    void LobbyScene::AddPlayer(const std::string &playerName, int playerId, bool isHost)
    {
        PlayerSlot &slot = playersData.emplace_back();
        slot.isHost = isHost;
        slot.playerId = playerId;
        slot.playerName = playerName;
        slot.playerScore = 0;
        UpdatePlayersList();
    }
    void LobbyScene::RemovePlayer(int index)
    {
        playersData.erase(playersData.begin() + index);
        UpdatePlayersList();
    }
    void LobbyScene::UpdatePlayersList()
    {
        UI::ClearGroup(2);
        const int offsetY = 70;
        for (int i = 0; i < playersData.size(); i++)
        {
            PlayerSlot &slot = playersData[i];
            File player = File();

            // TODO: get the player image from the playerImage obj
            // FileObject *playerImage = player.GetObject("playerImage");
            // FileImage fileImage = FileImage();
            // fileImage.LoadWithData(playerImage.Get<std::vector<int>("playerImageData_128x128");
            // std::string playerImagePath = fileImage.SaveTemp("playerImage.png");
            // Place 'playerImagePath' on the next 'AddImage' path

            // Main Button
            slot.mainButtonId = UI::AddButton(
                UI_Button(UI_Image("", {20, i * 50.f + offsetY}, {380, 45}, slot.isHost ? UI_Color::DarkYellow : UI_Color::Black_85),
                          UI_Text()),
                2);
            // Ban Button
            if (isHost && slot.playerId != playerId)
            {
                slot.banButtonId = UI::AddButton(UI_Button(UI_Image("", {290, i * 50.f + offsetY + 8}, {40, 30}, UI_Color::Yellow),
                                                           UI_Text("Kick", {}, 16, UI_Color::Black)),
                                                 2);
                UI::GetButton(slot.banButtonId).Disable();
            }
            else
            {
                slot.banButtonId = -1;
            }
            // Report Button
            if (slot.playerId != playerId)
            {
                slot.reportButtonId = UI::AddButton(UI_Button(UI_Image("", {335, i * 50.f + offsetY + 8}, {60, 30}, UI_Color::Red),
                                                              UI_Text("Report", {}, 16, UI_Color::White)),
                                                    2);
                UI::GetButton(slot.reportButtonId).Disable();
            }
            else
            {
                slot.reportButtonId = -1;
            }

            UI::AddImage(UI_Image("", {23, i * 50.f + offsetY + 2}, {40, 40}), 2, false);
            UI::AddText(UI_Text(slot.playerName + (slot.isHost ? " [HOST]" : ""), {70, i * 50.f + offsetY + 12}, 20), 2);
            slot.pointsTextId = UI::AddText(UI_Text(std::to_string(slot.playerScore), {350, i * 50.f + offsetY + 12}, 20,
                                                    UI_Color::Yellow, UI_Text_Mode::Default, UI_Text_Font::Standard, true),
                                            2);
            slot.pointsStaticTextId = UI::AddText(UI_Text("pts", {355, i * 50.f + offsetY + 12}, 20, UI_Color::White), 2);
        }
    }
    void LobbyScene::render()
    {
        renderSystem.start_draw();

        UI::Render();

        renderSystem.end_draw();
    }

    void LobbyScene::cleanup()
    {
        std::cout << "Cleaning up Lobby Scene..." << std::endl;

        // Detener música del menú
        if (musicEntity && musicEntity->HasComponent<CMP::sound>())
        {
            entityManager.sound_comp.Get(musicEntity)->state = CMP::SoundState::Stop;
            soundSystem.update(entityManager); // Aplicar el stop inmediatamente
        }
        changeToScene = -1;
        playersData.clear();

        // PLAYER LEAVES
        // TODO: Implementar salida del lobby usando NetworkManager
        // NetworkManager::SendLobbyLeave(playerId);
    }
} // namespace SCENE
