#include "LobbyScene_copy.hpp"
#include "../FilesSystem/FilesManager.hpp"
#include "../UI/UI.hpp"
#include "SceneIds.h"
#include "../Network/NetworkManager.h"
#include <sstream>

namespace SCENE
{

    LobbyScene_copy::LobbyScene_copy(AUDIO::FmodSoundEngine &se, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem)
        : Scene(renderSystem, inputSystem), entityManager(), soundEngine(se), soundSystem(soundEngine) {}

    void LobbyScene_copy::init()
    {
        std::cout << "=== Initializing Lobby Scene ===" << std::endl;

        // Crear entidad para música de menú
        musicEntity = entityManager.AddEntity();
        CMP::sound sound_cmp = CMP::sound{.sound_id = "menu_music", .volume = 0.6f, .loop = true, .is3d = false, .playOnStart = true};
        entityManager.sound_comp.Add(musicEntity, sound_cmp);
        
        // Inicializar UI para pedir nombre del jugador
        initNameInputUI();
    }
    
    void LobbyScene_copy::initUI()
    {
        // Esta función es requerida por la interfaz Scene
        // La UI se inicializa en initNameInputUI() o initLobbyUI()
        // dependiendo del estado
        if (!inLobby)
        {
            initNameInputUI();
        }
        else
        {
            initLobbyUI();
        }
    }
    
    void LobbyScene_copy::initNameInputUI()
    {
        UI::Clear();
        UI::AddText(UI_Text("ENTER YOUR NAME", Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 100), 40, UI_Color::White));
        UI::AddImage(UI_Image::Template_Background(UI_Color::DarkGray));
        
        // Campo de texto para nombre
        nameTextFieldId = UI::AddTextField(UI_TextField(
            UI_Image::Template_TextField(Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 250)),
            UI_Text("Player", Vector2D(), 25, UI_Color::Black),
            UI_Alignment::Left
        ));
        
        // Botón Continuar
        continueButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 320)),
            UI_Text("CONTINUE", Vector2D(0, 0), 25, UI_Color::Black)
        ));
        
        // Instrucción
        UI::AddText(UI_Text("Enter your player name (max 31 characters)", 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 200, 200), 20, UI_Color::White));
    }
    
    void LobbyScene_copy::initLobbyUI()
    {
        UI::Clear();
        lobbyNameTextId = UI::AddText(UI_Text("WAITING FOR PLAYERS...", Vector2D(25, 25), 35, UI_Color::White));
        UI::AddImage(UI_Image::Template_Background(UI_Color::Black_95));
        UI::AddImage(UI_Image("", {10, 10}, {400, 700}, UI_Color::Black_90));
        
        // Mostrar información del servidor
        std::string serverInfo = "Server: " + GameConfig::serverIP + ":" + std::to_string(GameConfig::serverPort);
        UI::AddText(UI_Text(serverInfo, Vector2D(25, 70), 20, UI_Color::White));
        
        // Mostrar nombre del jugador local
        UI::AddText(UI_Text("Your name: " + playerName, Vector2D(25, 100), 20, UI_Color::White));
    }

    void LobbyScene_copy::update(float deltaTime [[maybe_unused]])
    {
        handleInput();
        soundSystem.update(entityManager);
        
        // Si ya estamos en el lobby, actualizar la lista de jugadores
        if (inLobby)
        {
            updateLobbyState();
        }
    }

    void LobbyScene_copy::handleInput()
    {
        if (!inLobby)
        {
            // Modo input de nombre
            if (UI::GetButton(continueButtonId).IsClicked())
            {
                // Obtener nombre del campo de texto
                UI_TextField &nameField = UI::GetTextField(nameTextFieldId);
                std::string name = nameField.label.text;
                
                if (!name.empty())
                {
                    // Sonido de confirmación
                    Entity *sfxEntity = entityManager.AddEntity();
                    CMP::sound sound_cmp = CMP::sound{.sound_id = "sfx_confirm", .volume = 2.0f, .is3d = false, .playOnStart = true};
                    entityManager.sound_comp.Add(sfxEntity, sound_cmp);
                    
                    // Guardar nombre del jugador
                    playerName = name;
                    
                    // Conectar al servidor
                    if (NetworkManager::GetInstance().Connect(GameConfig::serverIP.c_str(), GameConfig::serverPort))
                    {
                        std::cout << "[LOBBY] Connected to server with name: " << playerName << "\n";
                        
                        // Enviar nombre del jugador al servidor
                        NetworkManager::GetInstance().SendPlayerName(playerName.c_str());
                        
                        inLobby = true;
                        initLobbyUI();
                    }
                    else
                    {
                        std::cout << "[LOBBY] Failed to connect to server\n";
                        // TODO: Mostrar error
                    }
                }
                return;
            }
        }
    }
    
    void LobbyScene_copy::updateLobbyState()
    {
        // Obtener estado del lobby desde NetworkManager
        auto& lobbyState = NetworkManager::GetInstance().GetLobbyState();
        
        // Verificar si la carrera ha comenzado
        if (lobbyState.raceStarted)
        {
            std::cout << "[LOBBY] Race started! Transitioning to game...\n";
            changeToScene = SCENE_GAME;
            return;
        }
        
        // Actualizar lista de jugadores
        UpdatePlayersList(lobbyState);
        
        // Mostrar temporizador si hay 2 jugadores
        if (lobbyState.playerCount >= 2)
        {
            std::stringstream timerText;
            timerText << "Starting in: " << static_cast<int>(lobbyState.countdownTimer) << "s";
            UI::AddText(UI_Text(timerText.str(), Vector2D(25, 130), 20, UI_Color::Yellow));
        }
        else
        {
            std::string waitingText = "Waiting for " + std::to_string(2 - lobbyState.playerCount) + " more player(s)...";
            UI::AddText(UI_Text(waitingText, Vector2D(25, 130), 20, UI_Color::White));
        }
    }
    
    void LobbyScene_copy::UpdatePlayersList(const NetLobbyUpdatePacket& lobbyState)
    {
        UI::ClearGroup(2);
        const int offsetY = 160;
        
        for (uint32_t i = 0; i < lobbyState.playerCount; i++)
        {
            const auto& player = lobbyState.players[i];
            UI::AddImage(UI_Image("", {20, i * 50.f + offsetY}, {380, 45}, UI_Color::Black_85), 2);
            UI::AddImage(UI_Image("", {23, i * 50.f + offsetY + 2}, {40, 40}), 2);
            UI::AddText(UI_Text(player.playerName, {70, i * 50.f + offsetY + 12}, 20), 2);
        }
    }

    void LobbyScene_copy::render()
    {
        renderSystem.start_draw();

        UI::Render();

        renderSystem.end_draw();
    }

    void LobbyScene_copy::cleanup()
    {
        std::cout << "Cleaning up Lobby Scene..." << std::endl;

        // Detener música del menú
        if (musicEntity && musicEntity->HasComponent<CMP::sound>())
        {
            entityManager.sound_comp.Get(musicEntity)->state = CMP::SoundState::Stop;
            soundSystem.update(entityManager); // Aplicar el stop inmediatamente
        }
        changeToScene = -1;
    }
} // namespace SCENE
