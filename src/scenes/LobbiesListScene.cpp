
#include "LobbiesListScene.hpp"
#include "../FilesSystem/FilesManager.hpp"
#include "../Network/NetworkManager.h"
#include "../UI/UI.hpp"
#include "SceneIds.h"
#include <string>

extern Preferences preferences;

namespace SCENE
{

    LobbiesListScene::LobbiesListScene(AUDIO::FmodSoundEngine &se, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem)
        : Scene(renderSystem, inputSystem), entityManager(), soundEngine(se), soundSystem(soundEngine) {}

    void LobbiesListScene::init()
    {
        std::cout << "=== Initializing Lobby Scene ===" << std::endl;

        // Crear entidad para música de menú
        musicEntity = entityManager.AddEntity();
        CMP::sound sound_cmp = CMP::sound{.sound_id = "menu_music", .volume = 0.6f, .loop = true, .is3d = false, .playOnStart = true};
        entityManager.sound_comp.Add(musicEntity, sound_cmp);
        playerId = preferences.player.id;
        
        // Conectar al servidor si no estamos ya conectados
        auto& networkManager = NetworkManager::GetInstance();
        if (!networkManager.HasLocalPlayerId())
        {
            std::cout << "[LOBBIES] Connecting to server at " 
                      << GameConfig::serverIP << ":" << GameConfig::serverPort << "...\n";
            bool connected = networkManager.Connect(
                GameConfig::serverIP.c_str(),  // IP del servidor (configurable)
                GameConfig::serverPort,        // Puerto del servidor (configurable)
                preferences.player.id,         // persistentId
                preferences.player.name.c_str() // nombre del jugador
            );
            
            if (connected)
            {
                std::cout << "[LOBBIES] Connected to server successfully\n";
            }
            else
            {
                std::cout << "[LOBBIES] ERROR: Failed to connect to server\n";
            }
        }
        else
        {
            std::cout << "[LOBBIES] Already connected to server (playerId=" 
                      << networkManager.GetLocalPlayerId() << ")\n";
        }
        
        initUI();
        UpdateLobbyList();
    }
    void LobbiesListScene::initUI()
    {
        Vector2D center = {renderSystem.getReferenceWidth() / 2.f, renderSystem.getReferenceHeight() / 2.f};
        Vector2D size = {renderSystem.getReferenceWidth() * 1.f, renderSystem.getReferenceHeight() * 1.f};
        UI::Clear();
        UI::AddText(UI_Text("MULTIPLAYER MODE", Vector2D(center.getX() - 150, 10), 30, UI_Color::White));
        UI::AddImage(UI_Image::Template_Background(UI_Color::Black_95));
        UI::AddImage(UI_Image("", {10, 10}, {size.getX() - 20, 40}, UI_Color::Black_90));
        UI::AddImage(UI_Image("", {10, 60}, {size.getX() - 20, size.getY() - 110}, UI_Color::Black_90));
        openMenuLobbyButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("",{20, 18}, {200, 25}, UI_Color::Green), UI_Text("Create Lobby", {}, 22)));
        exitButtonId =
            UI::AddButton(UI_Button(UI_Image::Template_Button("",{1180, 18}, {80, 25}, UI_Color::Red), UI_Text("Exit", {}, 22)));

        UI::AddImage(UI_Image::Template_Background(UI_Color(60, 60, 60, 200)), 20, false);
        UI::AddImage(UI_Image("", {center.getX() - 200, 150}, {400, 400}, UI_Color::Black_90), 20, false);
        UI::AddText(UI_Text("CREATE NEW LOBBY", {center.getX() - 120, 170}, 23), 20, false);
        lobbyNameTextFieldId = UI::AddTextField(
            UI_TextField(UI_Image::Template_TextField({center.getX() - 165, center.getY() - 150}, {330, 30}, UI_Color::Black_80),
                         UI_Text("Enter New Lobby Name...", {}, 18), UI_Alignment::Left, 0, 0, UI_Color::LightGray, 20),
            20, false);
        lobbyNameLengthTextId = UI::AddText(UI_Text("0 / 20", {center.getX() + 160, center.getY() - 144}, 18, UI_Color::LightGray,
                                                    UI_Text_Mode::Default, UI_Text_Font::Standard, true),
                                            20, false);
        UI::AddText(UI_Text("PLAYER COUNT", {center.getX() - 80, 270}, 20), 20, false);

        int offsetX = -155;
        lobbyPlayerCount2_ButtonId =
            UI::AddButton(UI_Button(UI_Image("", {center.getX() + offsetX, center.getY() - 50}, {75, 40}, UI_Color::DarkBlue),
                                    UI_Text("2", {}, 20), UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Blue),
                          20, false);
        offsetX += 80;
        lobbyPlayerCount4_ButtonId =
            UI::AddButton(UI_Button(UI_Image("", {center.getX() + offsetX, center.getY() - 50}, {75, 40}, UI_Color::DarkBlue),
                                    UI_Text("4", {}, 20), UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Blue),
                          20, false);
        offsetX += 80;
        lobbyPlayerCount8_ButtonId =
            UI::AddButton(UI_Button(UI_Image("", {center.getX() + offsetX, center.getY() - 50}, {75, 40}, UI_Color::DarkBlue),
                                    UI_Text("8", {}, 20), UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Blue),
                          20, false);
        offsetX += 80;
        lobbyPlayerCount12_ButtonId =
            UI::AddButton(UI_Button(UI_Image("", {center.getX() + offsetX, center.getY() - 50}, {75, 40}, UI_Color::DarkBlue),
                                    UI_Text("12", {}, 20), UI_Alignment::Center, 0, 0, UI_Color::Auto, UI_Color::Blue),
                          20, false);

        createLobbyButtonId =
            UI::AddButton(UI_Button(UI_Image("", {center.getX() - 105, center.getY() + 140}, {100, 40}, UI_Color::Green),
                                    UI_Text("Create", {}, 20, UI_Color::Black)),
                          20, false);
        cancelCreateLobbyButtonId =
            UI::AddButton(UI_Button(UI_Image("", {center.getX() + 5, center.getY() + 140}, {100, 40}, UI_Color::Red),
                                    UI_Text("Cancel", {}, 20, UI_Color::White)),
                          20, false);
        UI::GetButton(lobbyPlayerCount8_ButtonId).Select();
        UI::HideGroup(20);
    }

    void LobbiesListScene::update(float deltaTime [[maybe_unused]])
    {
        // Actualizar NetworkManager
        NetworkManager::GetInstance().Update(deltaTime);
        
        // Actualizar lista de salas periódicamente
        static float updateTimer = 0.0f;
        updateTimer += deltaTime;
        if (updateTimer >= 1.0f)  // Actualizar cada segundo
        {
            UpdateLobbyList();
            updateTimer = 0.0f;
        }
        
        handleInput();
        soundSystem.update(entityManager);
    }

    void LobbiesListScene::handleInput()
    {
        if (UI::GetButton(openMenuLobbyButtonId).IsClicked())
        {
            isCreatingLobby = true;
            UI::ShowGroup(20);
        }
        if (UI::GetButton(cancelCreateLobbyButtonId).IsClicked())
        {
            isCreatingLobby = false;
            UI::HideGroup(20);
        }
        if (isCreatingLobby)
        {
            auto &lobbyTextField = UI::GetTextField(lobbyNameTextFieldId);
            auto &lobbyNameCountText = UI::GetText(lobbyNameLengthTextId);
            if (lobbyTextField.label.text.size() < 3)
            {
                lobbyNameCountText.color = UI_Color::Red;
            }
            else
            {
                lobbyNameCountText.color = UI_Color::Green;
            }
            lobbyNameCountText.text =
                std::to_string(lobbyTextField.label.text.size()) + " / " + std::to_string(lobbyTextField.charLimit);
            lobbyNameCountText.Update();
            if (UI::GetButton(createLobbyButtonId).IsClicked())
            {
                if (lobbyTextField.label.text.size() < 3)
                {
                    lobbyTextField.Select();
                }
                else
                {
                    preferences.lobbyMaxPlayerCount = newLobbyMaxPlayerCount;
                    preferences.lobbyName = lobbyTextField.label.text;
                    
                    // Usar NetworkManager en lugar de API
                    NetworkManager::GetInstance().CreateRoom(
                        preferences.lobbyName.c_str(), 
                        preferences.lobbyMaxPlayerCount,
                        false,  // No es privada
                        ""      // Sin contraseña
                    );
                    
                    // El creador de la sala es el host
                    GameConfig::isHost = true;
                    preferences.isHost = true;
                    changeToScene = SCENE_LOBBY;
                    return;
                }
            }
            if (UI::GetButton(lobbyPlayerCount2_ButtonId).IsClicked())
            {
                newLobbyMaxPlayerCount = 2;
                UI::GetButton(lobbyPlayerCount2_ButtonId).Select();
                UI::GetButton(lobbyPlayerCount4_ButtonId).Unselect();
                UI::GetButton(lobbyPlayerCount8_ButtonId).Unselect();
                UI::GetButton(lobbyPlayerCount12_ButtonId).Unselect();
            }
            if (UI::GetButton(lobbyPlayerCount4_ButtonId).IsClicked())
            {
                newLobbyMaxPlayerCount = 4;
                UI::GetButton(lobbyPlayerCount4_ButtonId).Select();
                UI::GetButton(lobbyPlayerCount2_ButtonId).Unselect();
                UI::GetButton(lobbyPlayerCount8_ButtonId).Unselect();
                UI::GetButton(lobbyPlayerCount12_ButtonId).Unselect();
            }
            if (UI::GetButton(lobbyPlayerCount8_ButtonId).IsClicked())
            {
                newLobbyMaxPlayerCount = 8;
                UI::GetButton(lobbyPlayerCount8_ButtonId).Select();
                UI::GetButton(lobbyPlayerCount2_ButtonId).Unselect();
                UI::GetButton(lobbyPlayerCount4_ButtonId).Unselect();
                UI::GetButton(lobbyPlayerCount12_ButtonId).Unselect();
            }
            if (UI::GetButton(lobbyPlayerCount12_ButtonId).IsClicked())
            {
                newLobbyMaxPlayerCount = 12;
                UI::GetButton(lobbyPlayerCount12_ButtonId).Select();
                UI::GetButton(lobbyPlayerCount2_ButtonId).Unselect();
                UI::GetButton(lobbyPlayerCount4_ButtonId).Unselect();
                UI::GetButton(lobbyPlayerCount8_ButtonId).Unselect();
            }
            return;
        }
        if (UI::GetButton(exitButtonId).IsClicked())
        {
            changeToScene = SCENE_MENU;
            return;
        }
        for (auto &lobby : lobbies)
        {
            if (UI::GetButton(lobby.joinLobbyButtonId).IsClicked() && lobby.playerCount < lobby.maxPlayerCount)
            {
                preferences.lobbyMaxPlayerCount = lobby.maxPlayerCount;
                preferences.lobbyName = lobby.name;
                
                // Usar NetworkManager en lugar de API
                NetworkManager::GetInstance().JoinRoom(lobby.id);
                
                // El que se une a una sala NO es el host
                GameConfig::isHost = false;
                preferences.isHost = false;
                changeToScene = SCENE_LOBBY;
                return;
            }
        }
    }

    void LobbiesListScene::UpdateLobbyList()
    {
        lobbies.clear();
        
        // Obtener lista de salas desde NetworkManager
        auto& networkManager = NetworkManager::GetInstance();
        const auto& availableRooms = networkManager.GetAvailableRooms();
        
        UI::ClearGroup(2);
        
        float offsetX;
        float offsetY = 70;
        float offsetStepY = 50;
        
        for (const auto& room : availableRooms)
        {
            offsetX = 20;
            Lobby lobby{};
            
            lobby.id = room.roomId;
            lobby.name = room.roomName;
            lobby.playerCount = room.playerCount;
            lobby.maxPlayerCount = room.maxPlayers;
            
            // Buscar el host de la sala
            lobby.hostId = 0;
            lobby.hostName = "Unknown";
            for (uint32_t i = 0; i < room.playerCount; i++)
            {
                if (room.players[i].isHost)
                {
                    lobby.hostId = room.players[i].playerId;
                    lobby.hostName = room.players[i].playerName;
                    break;
                }
            }
            
            lobby.joinLobbyButtonId =
                UI::AddButton(UI_Button(UI_Image("", {offsetX, offsetY}, {1000, 40}, UI_Color::Black_85), UI_Text()), 2);
            offsetX += 20;
            offsetY += 10;
            UI::AddText(UI_Text(lobby.name, {offsetX, offsetY}, 20), 2);
            offsetX += 400;
            UI::AddText(UI_Text("Hosted by: ", {offsetX, offsetY}, 20), 2);
            offsetX += 120;
            UI::AddText(UI_Text(lobby.hostName, {offsetX, offsetY}, 20, UI_Color::Yellow), 2);
            offsetX += 250;
            UI::AddText(UI_Text(std::to_string(lobby.playerCount) + " / " + std::to_string(lobby.maxPlayerCount), {offsetX, offsetY}, 20,
                                UI_Color::Blue),
                        2);
            offsetX += 100;
            // Ping no disponible en el nuevo sistema, mostrar 0
            UI::AddText(UI_Text("0 ms", {offsetX, offsetY}, 20, UI_Color::Green), 2);
            offsetY += offsetStepY - 10;
            lobbies.push_back(lobby);
        }
    }

    void LobbiesListScene::render()
    {
        renderSystem.start_draw();

        UI::Render();

        renderSystem.end_draw();
    }

    void LobbiesListScene::cleanup()
    {
        std::cout << "Cleaning up Lobbies List Scene..." << std::endl;

        // Detener música del menú
        if (musicEntity && musicEntity->HasComponent<CMP::sound>())
        {
            entityManager.sound_comp.Get(musicEntity)->state = CMP::SoundState::Stop;
            soundSystem.update(entityManager); // Aplicar el stop inmediatamente
        }
        lobbies.clear();
        changeToScene = -1;
        isCreatingLobby = false;

        // Si estamos en una sala, salir de ella
        if (NetworkManager::GetInstance().IsInRoom())
        {
            NetworkManager::GetInstance().LeaveRoom();
        }
    }
} // namespace SCENE
