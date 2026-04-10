#include "SalaScene.hpp"
#include "../UI/UI.hpp"
#include "SceneIds.h"
#include <sstream>
#include <iomanip>

namespace SCENE
{

    SalaScene::SalaScene(AUDIO::FmodSoundEngine &se, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem)
        : Scene(renderSystem, inputSystem), entityManager(), soundEngine(se), soundSystem(soundEngine) {}

    void SalaScene::init()
    {
        std::cout << "=== Inicializando SalaScene (Sistema Unificado) ===" << std::endl;

        // Crear entidad para música
        musicEntity = entityManager.AddEntity();
        CMP::sound sound_cmp = CMP::sound{.sound_id = "menu_music", .volume = 0.6f, .loop = true, .is3d = false, .playOnStart = true};
        entityManager.sound_comp.Add(musicEntity, sound_cmp);
        
        // Conectar automáticamente al servidor al iniciar
        conectarAlServidor();
        
        // Inicializar UI según estado actual
        initUI();
    }
    
    void SalaScene::initUI()
    {
        UI::Clear();
        switch (estadoActual)
        {
            case Estado::PEDIR_NOMBRE:
                initUIPedirNombre();
                break;
            case Estado::MENU_PRINCIPAL:
                initUIMenuPrincipal();
                break;
            case Estado::CREAR_SALA:
                initUICrearSala();
                break;
            case Estado::LISTAR_SALAS:
                initUIListarSalas();
                break;
            case Estado::EN_SALA:
                initUIEnSala();
                break;
            case Estado::CONFIGURAR_IP:
                initUIConfigurarIP();
                break;
        }
    }
    
    void SalaScene::initUIPedirNombre()
    {
        UI::Clear();
        UI::AddText(UI_Text("INGRESA TU NOMBRE", Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 100), 40, UI_Color::White));
        UI::AddImage(UI_Image::Template_Background(UI_Color::DarkGray));
        
        // Campo de texto para nombre
        nombreTextFieldId = UI::AddTextField(UI_TextField(
            UI_Image::Template_TextField(Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 250)),
            UI_Text("Jugador", Vector2D(), 25, UI_Color::Black),
            UI_Alignment::Left
        ));
        
        // Botón Continuar
        continuarButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 320)),
            UI_Text("CONTINUAR", Vector2D(0, 0), 25, UI_Color::Black)
        ));
        
        // Instrucción
        UI::AddText(UI_Text("Este nombre se usará en las salas multijugador", 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 200, 200), 20, UI_Color::White));
    }
    
    void SalaScene::initUIMenuPrincipal()
    {
        UI::Clear();
        UI::AddText(UI_Text("SALAS MULTIJUGADOR", Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 80), 40, UI_Color::White));
        UI::AddImage(UI_Image::Template_Background(UI_Color::DarkGray));
        
        // Información del jugador
        UI::AddText(UI_Text("Jugador: " + playerName, 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 140), 25, UI_Color::White));
        UI::AddText(UI_Text("Servidor: " + serverIP + ":" + std::to_string(GameConfig::serverPort), 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 170), 20, UI_Color::LightGray));
        
        // Botones principales
        crearSalaButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 250)),
            UI_Text("CREAR SALA", Vector2D(0, 0), 25, UI_Color::Black)
        ));
        
        unirseSalaButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 310)),
            UI_Text("UNIRSE A SALA", Vector2D(0, 0), 25, UI_Color::Black)
        ));
        
        configurarIPButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 370)),
            UI_Text("CONFIGURAR IP", Vector2D(0, 0), 25, UI_Color::Black)
        ));
        
        volverButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 430)),
            UI_Text("VOLVER AL MENÚ", Vector2D(0, 0), 25, UI_Color::Black)
        ));
    }
    
    void SalaScene::initUICrearSala()
    {
        UI::Clear();
        UI::AddText(UI_Text("CREAR NUEVA SALA", Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 80), 40, UI_Color::White));
        UI::AddImage(UI_Image::Template_Background(UI_Color::DarkGray));
        
        // Nombre de la sala
        UI::AddText(UI_Text("Nombre de la sala:", 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 140), 25, UI_Color::White));
        nombreSalaTextFieldId = UI::AddTextField(UI_TextField(
            UI_Image::Template_TextField(Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 170)),
            UI_Text("Sala de " + playerName, Vector2D(), 25, UI_Color::Black),
            UI_Alignment::Left
        ));
        
        // Jugadores máximos
        UI::AddText(UI_Text("Jugadores máximos: 4", 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 220), 25, UI_Color::White));
        // Nota: Implementar slider si es necesario
        
        // Sala privada
        UI::AddText(UI_Text("Sala privada:", 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 270), 25, UI_Color::White));
        // Nota: Implementar checkbox si es necesario
        
        // Contraseña (si es privada)
        UI::AddText(UI_Text("Contraseña (opcional):", 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 320), 25, UI_Color::White));
        passwordTextFieldId = UI::AddTextField(UI_TextField(
            UI_Image::Template_TextField(Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 350)),
            UI_Text("", Vector2D(), 25, UI_Color::Black),
            UI_Alignment::Left
        ));
        
        // Botones
        crearSalaConfirmarId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 420)),
            UI_Text("CREAR SALA", Vector2D(0, 0), 25, UI_Color::Black)
        ));
        
        volverButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 480)),
            UI_Text("VOLVER", Vector2D(0, 0), 25, UI_Color::Black)
        ));
    }
    
    void SalaScene::initUIListarSalas()
    {
        UI::Clear();
        UI::AddText(UI_Text("SALAS DISPONIBLES", Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 80), 40, UI_Color::White));
        UI::AddImage(UI_Image::Template_Background(UI_Color::DarkGray));
        
        // Actualizar lista de salas
        actualizarListaSalas();
        
        // Botón Volver
        volverButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 550)),
            UI_Text("VOLVER", Vector2D(0, 0), 25, UI_Color::Black)
        ));
        
        // Botón Actualizar
        actualizarButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f + 50, 550)),
            UI_Text("ACTUALIZAR", Vector2D(0, 0), 25, UI_Color::Black)
        ));
    }
    
    void SalaScene::initUIEnSala()
    {
        UI::Clear();
        UI::AddText(UI_Text("SALA ACTIVA", Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 80), 40, UI_Color::White));
        UI::AddImage(UI_Image::Template_Background(UI_Color::DarkGray));
        
        // Información de la sala
        UI::AddText(UI_Text("Nombre: [Nombre de Sala]", 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 140), 25, UI_Color::White));
        UI::AddText(UI_Text("Jugadores: 1/4", 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 170), 25, UI_Color::White));
        
        if (esHost)
        {
            UI::AddText(UI_Text("Eres el HOST de esta sala", 
                Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 200), 25, UI_Color::Yellow));
        }
        
        // Lista de jugadores
        UI::AddText(UI_Text("Jugadores en sala:", 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 250), 25, UI_Color::White));
        
        // Ejemplo de jugador
        UI::AddText(UI_Text("• " + playerName + (estaListo ? " ✓" : ""), 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 140, 290), 25, 
            estaListo ? UI_Color::Green : UI_Color::White));
        
        // Botones
        if (esHost)
        {
            iniciarJuegoButtonId = UI::AddButton(UI_Button(
                UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 400)),
                UI_Text("INICIAR JUEGO", Vector2D(0, 0), 25, UI_Color::Black)
            ));
        }
        
        listoButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, esHost ? 460 : 400)),
            UI_Text(estaListo ? "NO LISTO" : "LISTO", Vector2D(0, 0), 25, UI_Color::Black)
        ));
        
        salirSalaButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, esHost ? 520 : 460)),
            UI_Text("SALIR DE LA SALA", Vector2D(0, 0), 25, UI_Color::Black)
        ));
    }
    
    void SalaScene::initUIConfigurarIP()
    {
        UI::Clear();
        UI::AddText(UI_Text("CONFIGURAR SERVIDOR", Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 80), 40, UI_Color::White));
        UI::AddImage(UI_Image::Template_Background(UI_Color::DarkGray));
        
        // Campo de texto para IP
        UI::AddText(UI_Text("Dirección IP del servidor:", 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 140), 25, UI_Color::White));
        
        ipTextFieldId = UI::AddTextField(UI_TextField(
            UI_Image::Template_TextField(Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 170)),
            UI_Text(serverIP, Vector2D(), 25, UI_Color::Black),
            UI_Alignment::Left
        ));
        
        // Botón Conectar/Guardar
        conectarButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 240)),
            UI_Text("GUARDAR Y CONECTAR", Vector2D(0, 0), 25, UI_Color::Black)
        ));
        
        // Botón Volver
        volverButtonId = UI::AddButton(UI_Button(
            UI_Image::Template_Button("",Vector2D(renderSystem.getReferenceWidth() / 2.f - 150, 300)),
            UI_Text("VOLVER", Vector2D(0, 0), 25, UI_Color::Black)
        ));
        
        // Instrucción
        UI::AddText(UI_Text("Ejemplo: 127.0.0.1 (localhost) o 192.168.1.100", 
            Vector2D(renderSystem.getReferenceWidth() / 2.f - 200, 200), 20, UI_Color::LightGray));
    }

    void SalaScene::update(float deltaTime [[maybe_unused]])
    {
        handleInput();
        soundSystem.update(entityManager);
        updateEstado();
    }

    void SalaScene::handleInput()
    {
        switch (estadoActual)
        {
            case Estado::PEDIR_NOMBRE:
                if (UI::GetButton(continuarButtonId).IsClicked())
                {
                    UI_TextField &nameField = UI::GetTextField(nombreTextFieldId);
                    std::string name = nameField.label.text;
                    
                    if (!name.empty())
                    {
                        reproducirSonidoConfirmacion();
                        playerName = name;
                        estadoActual = Estado::MENU_PRINCIPAL;
                        initUI();
                    }
                }
                break;
                
            case Estado::MENU_PRINCIPAL:
                if (UI::GetButton(crearSalaButtonId).IsClicked())
                {
                    reproducirSonidoConfirmacion();
                    estadoActual = Estado::CREAR_SALA;
                    initUI();
                }
                else if (UI::GetButton(unirseSalaButtonId).IsClicked())
                {
                    reproducirSonidoConfirmacion();
                    estadoActual = Estado::LISTAR_SALAS;
                    initUI();
                }
                else if (UI::GetButton(configurarIPButtonId).IsClicked())
                {
                    reproducirSonidoConfirmacion();
                    estadoActual = Estado::CONFIGURAR_IP;
                    initUI();
                }
                else if (UI::GetButton(volverButtonId).IsClicked())
                {
                    reproducirSonidoCancelacion();
                    changeToScene = SCENE_MENU; // Volver al menú principal
                }
                break;
                
            case Estado::CREAR_SALA:
                if (UI::GetButton(crearSalaConfirmarId).IsClicked())
                {
                    std::cout << "[DEBUG] Botón CREAR SALA presionado\n";
                    reproducirSonidoConfirmacion();
                    
                    // Obtener datos del formulario
                    UI_TextField &nombreSalaField = UI::GetTextField(nombreSalaTextFieldId);
                    UI_TextField &passwordField = UI::GetTextField(passwordTextFieldId);
                    
                    std::string nombreSala = nombreSalaField.label.text;
                    std::string password = passwordField.label.text;
                    
                    std::cout << "[DEBUG] Nombre de sala: '" << nombreSala << "', Contraseña: '" << password << "'\n";
                    
                    if (!nombreSala.empty())
                    {
                        std::cout << "[DEBUG] Nombre no vacío, intentando crear sala...\n";
                        
                        // Verificar si estamos conectados al servidor
                        if (!conectadoAlServidor)
                        {
                            std::cout << "[DEBUG] No conectado al servidor, intentando reconectar...\n";
                            conectarAlServidor();
                        }
                        
                        if (conectadoAlServidor)
                        {
                            std::cout << "[DEBUG] Conectado al servidor, llamando a CreateRoom...\n";
                            // Crear sala en el servidor
                            NetworkManager::GetInstance().CreateRoom(
                                nombreSala.c_str(),
                                4, // Jugadores máximos por defecto
                                false, // No privada por defecto
                                password.empty() ? nullptr : password.c_str()
                            );
                            
                            std::cout << "[DEBUG] CreateRoom llamado, cambiando a estado EN_SALA...\n";
                            // Cambiar a estado de espera de confirmación
                            estadoActual = Estado::EN_SALA;
                            esHost = true;
                            salaActualId = 0; // Se establecerá cuando recibamos confirmación
                            esperandoConfirmacionSala = true;
                            tiempoEsperaConfirmacion = 0.0f;
                            initUI();
                        }
                        else
                        {
                            std::cout << "[DEBUG] ERROR: No se pudo conectar al servidor\n";
                            mostrarError("No se pudo conectar al servidor. Verifica que el servidor esté corriendo.");
                        }
                    }
                    else
                    {
                        std::cout << "[DEBUG] ERROR: Nombre de sala vacío\n";
                        mostrarError("El nombre de la sala no puede estar vacío.");
                    }
                }
                else if (UI::GetButton(volverButtonId).IsClicked())
                {
                    std::cout << "[DEBUG] Botón VOLVER presionado\n";
                    reproducirSonidoCancelacion();
                    estadoActual = Estado::MENU_PRINCIPAL;
                    initUI();
                }
                break;
                
            case Estado::LISTAR_SALAS:
                // Verificar clic en botón Actualizar
                if (UI::GetButton(actualizarButtonId).IsClicked())
                {
                    reproducirSonidoConfirmacion();
                    actualizarListaSalas();
                }
                
                // Verificar clic en botón Volver
                if (UI::GetButton(volverButtonId).IsClicked())
                {
                    reproducirSonidoCancelacion();
                    estadoActual = Estado::MENU_PRINCIPAL;
                    initUI();
                }
                
                // Verificar clic en botones de sala
                for (const auto& [buttonId, salaIndex] : salaButtonIndices)
                {
                    if (UI::GetButton(buttonId).IsClicked())
                    {
                        reproducirSonidoConfirmacion();
                        salaSeleccionadaIndex = salaIndex;
                        unirseASalaSeleccionada();
                        break;
                    }
                }
                break;
                
            case Estado::EN_SALA:
                if (esHost && UI::GetButton(iniciarJuegoButtonId).IsClicked())
                {
                    reproducirSonidoConfirmacion();
                    std::cout << "[SALASCENE] Host iniciando juego para sala ID=" << salaActualId << "\n";
                    
                    // Enviar comando al servidor para iniciar el juego para TODOS los jugadores
                    if (salaActualId != 0)
                    {
                        NetworkManager::GetInstance().StartGame();
                        std::cout << "[SALASCENE] Comando StartGame enviado al servidor\n";
                    }
                    else
                    {
                        std::cout << "[SALASCENE] ERROR: salaActualId es 0, no se puede iniciar juego\n";
                    }
                    
                    // El cambio de escena se hará cuando recibamos confirmación del servidor
                    // a través de actualizarEstadoSala() cuando roomUpdate.roomInfo.isInGame sea true
                }
                else if (UI::GetButton(listoButtonId).IsClicked())
                {
                    reproducirSonidoConfirmacion();
                    estaListo = !estaListo;
                    
                    // Enviar estado de "listo" al servidor
                    if (NetworkManager::GetInstance().HasLocalPlayerId())
                    {
                        NetworkManager::GetInstance().SetPlayerReady(estaListo);
                        std::cout << "[SALASCENE] Estado 'listo' enviado al servidor: " << (estaListo ? "Listo" : "No listo") << "\n";
                    }
                    
                    initUI(); // Refrescar UI para mostrar nuevo estado
                }
                else if (UI::GetButton(salirSalaButtonId).IsClicked())
                {
                    reproducirSonidoCancelacion();
                    
                    // Salir de la sala en el servidor
                    if (salaActualId != 0)
                    {
                        NetworkManager::GetInstance().LeaveRoom();
                        std::cout << "[SALASCENE] Saliendo de la sala ID=" << salaActualId << "\n";
                    }
                    
                    estadoActual = Estado::MENU_PRINCIPAL;
                    salaActualId = 0;
                    esHost = false;
                    estaListo = false;
                    initUI();
                }
                break;
                
            case Estado::CONFIGURAR_IP:
                if (UI::GetButton(conectarButtonId).IsClicked())
                {
                    UI_TextField &ipField = UI::GetTextField(ipTextFieldId);
                    std::string ip = ipField.label.text;
                    
                    if (!ip.empty())
                    {
                        reproducirSonidoConfirmacion();
                        serverIP = ip;
                        GameConfig::serverIP = ip;
                        
                        // Intentar conectar
                        conectarAlServidor();
                        
                        estadoActual = Estado::MENU_PRINCIPAL;
                        initUI();
                    }
                }
                else if (UI::GetButton(volverButtonId).IsClicked())
                {
                    reproducirSonidoCancelacion();
                    estadoActual = Estado::MENU_PRINCIPAL;
                    initUI();
                }
                break;
        }
    }
    
    void SalaScene::updateEstado()
    {
        // Actualizar estado de la red si estamos conectados
        if (conectadoAlServidor)
        {
            NetworkManager::GetInstance().Update(0.016f); // 60 FPS
            
            // Enviar paquete de keep-alive periódicamente
            static float tiempoDesdeUltimoKeepAlive = 0.0f;
            tiempoDesdeUltimoKeepAlive += 0.016f;
            
            if (tiempoDesdeUltimoKeepAlive >= 1.0f) // Cada segundo
            {
                enviarKeepAlive();
                tiempoDesdeUltimoKeepAlive = 0.0f;
            }
            
            // Si estamos en una sala, actualizar estado
            if (estadoActual == Estado::EN_SALA)
            {
                actualizarEstadoSala();
            }
            
            // Actualizar lista de salas periódicamente solo si estamos en LISTAR_SALAS
            // NO en MENU_PRINCIPAL para evitar que aparezcan salas automáticamente
            static float tiempoDesdeUltimaActualizacion = 0.0f;
            tiempoDesdeUltimaActualizacion += 0.016f;
            
            if (tiempoDesdeUltimaActualizacion >= 1.0f) // Cada segundo
            {
                // Actualizar lista de salas solo si estamos en LISTAR_SALAS
                if (estadoActual == Estado::LISTAR_SALAS)
                {
                    actualizarListaSalas();
                }
                tiempoDesdeUltimaActualizacion = 0.0f;
            }
        }
    }
    
    void SalaScene::conectarAlServidor()
    {
        std::cout << "[DEBUG] Intentando conectar al servidor: " << serverIP << ":" << GameConfig::serverPort << "\n";
        
        if (NetworkManager::GetInstance().Connect(serverIP.c_str(), GameConfig::serverPort))
        {
            conectadoAlServidor = true;
            std::cout << "[SALASCENE] Conectado al servidor: " << serverIP << ":" << GameConfig::serverPort << "\n";
            
            // Enviar nombre del jugador
            NetworkManager::GetInstance().SendPlayerName(playerName.c_str());
            std::cout << "[DEBUG] Nombre del jugador enviado: " << playerName << "\n";
        }
        else
        {
            conectadoAlServidor = false;
            std::cout << "[DEBUG] ERROR: No se pudo conectar al servidor: " << serverIP << ":" << GameConfig::serverPort << "\n";
            mostrarError("No se pudo conectar al servidor: " + serverIP);
        }
    }
    
    void SalaScene::desconectarDelServidor()
    {
        // Nota: NetworkManager no tiene método de desconexión explícito
        conectadoAlServidor = false;
        std::cout << "[SALASCENE] Desconectado del servidor\n";
    }
    
    void SalaScene::actualizarListaSalas()
    {
        // Limpiar listas anteriores
        salaIdsDisponibles.clear();
        salaButtonIndices.clear();
        
        // Obtener lista de salas del NetworkManager
        auto& roomList = NetworkManager::GetInstance().GetRoomList();
        
        // Loggear información de depuración
        std::cout << "[SALASCENE] actualizarListaSalas() - roomCount: " << roomList.roomCount << "\n";
        for (uint32_t i = 0; i < roomList.roomCount; i++)
        {
            const auto& room = roomList.rooms[i];
            std::cout << "[SALASCENE]   Sala " << i << ": ID=" << room.roomId 
                      << ", Name='" << room.roomName << "', Players=" << room.playerCount 
                      << "/" << room.maxPlayers << ", Private=" << (room.isPrivate ? "Yes" : "No") 
                      << ", InGame=" << (room.isInGame ? "Yes" : "No") << "\n";
        }
        
        // Limpiar UI de salas (grupo 1 para salas)
        UI::ClearGroup(1);
        
        int yPos = 150;
        for (uint32_t i = 0; i < roomList.roomCount && i < 8; i++) // Máximo 8 salas visibles
        {
            const auto& room = roomList.rooms[i];
            salaIdsDisponibles.push_back(room.roomId);
            
            // Crear botón para la sala
            std::string salaText = std::string(room.roomName) + " (" + std::to_string(room.playerCount) + "/" + std::to_string(room.maxPlayers) + ")";
            if (room.isPrivate)
            {
                salaText += " [PRIVADA]";
            }
            if (room.isInGame)
            {
                salaText += " [EN JUEGO]";
            }
            
            int salaButtonId = UI::AddButton(UI_Button(
                UI_Image("", {renderSystem.getReferenceWidth() / 2.f - 150, static_cast<float>(yPos)}, {300, 40}, UI_Color::Black_85),
                UI_Text(salaText, Vector2D(0, 0), 20, UI_Color::White)
            ), 1);
            
            // Guardar el índice de la sala para este botón
            salaButtonIndices[salaButtonId] = i;
            yPos += 50;
        }
        
        if (roomList.roomCount == 0)
        {
            std::cout << "[SALASCENE] No hay salas disponibles, mostrando mensaje en UI\n";
            UI::AddText(UI_Text("No hay salas disponibles", 
                Vector2D(renderSystem.getReferenceWidth() / 2.f - 100, 200), 25, UI_Color::White), 1);
        }
        else
        {
            std::cout << "[SALASCENE] Mostrando " << roomList.roomCount << " salas en la UI\n";
        }
    }
    
    void SalaScene::unirseASalaSeleccionada()
    {
        if (salaSeleccionadaIndex >= 0 && salaSeleccionadaIndex < salaIdsDisponibles.size())
        {
            uint32_t salaId = salaIdsDisponibles[salaSeleccionadaIndex];
            NetworkManager::GetInstance().JoinRoom(salaId);
            
            // Cambiar a estado de espera de confirmación
            estadoActual = Estado::EN_SALA;
            salaActualId = salaId;
            esHost = false;
            esperandoConfirmacionSala = true;
            tiempoEsperaConfirmacion = 0.0f;
            initUI();
        }
    }
    
    void SalaScene::actualizarEstadoSala()
    {
        // Obtener actualización de sala del NetworkManager
        auto& roomUpdate = NetworkManager::GetInstance().GetRoomUpdate();
        
        // Verificar si el juego ha comenzado (para TODOS los jugadores, no solo el host)
        if (roomUpdate.roomInfo.isInGame && roomUpdate.roomInfo.roomId != 0)
        {
            std::cout << "[SALASCENE] *** GAME STARTED DETECTED! ***\n";
            std::cout << "[SALASCENE]   RoomID: " << roomUpdate.roomInfo.roomId << "\n";
            std::cout << "[SALASCENE]   isHost: " << (esHost ? "Yes" : "No") << "\n";
            std::cout << "[SALASCENE]   Changing to SCENE_GAME...\n";
            changeToScene = SCENE_GAME;
            return;
        }
        
        // Si estamos esperando confirmación de creación/unión a sala
        if (esperandoConfirmacionSala)
        {
            tiempoEsperaConfirmacion += 0.016f;
            
            // Verificar si hemos recibido información de sala válida
            if (roomUpdate.roomInfo.roomId != 0)
            {
                // ¡Confirmación recibida!
                salaActualId = roomUpdate.roomInfo.roomId;
                esperandoConfirmacionSala = false;
                tiempoEsperaConfirmacion = 0.0f;
                
                std::cout << "[SALASCENE] Sala confirmada: ID=" << salaActualId 
                          << ", Nombre='" << roomUpdate.roomInfo.roomName << "'\n";
                
                // Actualizar UI para mostrar información real de la sala
                initUI();
            }
            else if (tiempoEsperaConfirmacion > 5.0f) // Timeout después de 5 segundos
            {
                // Timeout - no se recibió confirmación
                esperandoConfirmacionSala = false;
                tiempoEsperaConfirmacion = 0.0f;
                
                mostrarError("No se pudo crear/entrar a la sala. Timeout.");
                estadoActual = Estado::MENU_PRINCIPAL;
                initUI();
            }
        }
        
        // Actualizar UI con información de la sala
        // Esto incluiría lista de jugadores, estado de "listo", etc.
    }
    
    void SalaScene::reproducirSonidoConfirmacion()
    {
        Entity *sfxEntity = entityManager.AddEntity();
        CMP::sound sound_cmp = CMP::sound{.sound_id = "sfx_confirm", .volume = 2.0f, .is3d = false, .playOnStart = true};
        entityManager.sound_comp.Add(sfxEntity, sound_cmp);
    }
    
    void SalaScene::reproducirSonidoCancelacion()
    {
        Entity *sfxEntity = entityManager.AddEntity();
        CMP::sound sound_cmp = CMP::sound{.sound_id = "sfx_cancel", .volume = 2.0f, .is3d = false, .playOnStart = true};
        entityManager.sound_comp.Add(sfxEntity, sound_cmp);
    }
    
    void SalaScene::mostrarError(const std::string& mensaje)
    {
        std::cout << "[ERROR] " << mensaje << "\n";
        // TODO: Mostrar error en UI
    }
    
    void SalaScene::mostrarMensaje(const std::string& mensaje)
    {
        std::cout << "[INFO] " << mensaje << "\n";
        // TODO: Mostrar mensaje en UI
    }
    
    void SalaScene::enviarKeepAlive()
    {
        if (NetworkManager::GetInstance().HasLocalPlayerId())
        {
            NetPlayerUpdatePacket pkt{};
            pkt.playerId = NetworkManager::GetInstance().GetLocalPlayerId();
            pkt.px = 0.0f;
            pkt.py = 0.0f;
            pkt.pz = 0.0f;
            pkt.vx = 0.0f;
            pkt.vy = 0.0f;
            pkt.vz = 0.0f;
            pkt.rotation = 0.0f;
            
            NetworkManager::GetInstance().SendPlayerState(pkt);
            
            // Debug: loggear cada 10 keep-alives (cada 10 segundos)
            static int keepAliveCounter = 0;
            if (keepAliveCounter++ % 10 == 0)
            {
                std::cout << "[SALASCENE] Sending keep-alive with ID=" << pkt.playerId << "\n";
            }
        }
    }

    void SalaScene::render()
    {
        renderSystem.start_draw();

        UI::Render();

        renderSystem.end_draw();
    }

    void SalaScene::cleanup()
    {
        std::cout << "Limpiando SalaScene..." << std::endl;

        // Detener música
        if (musicEntity && musicEntity->HasComponent<CMP::sound>())
        {
            entityManager.sound_comp.Get(musicEntity)->state = CMP::SoundState::Stop;
            soundSystem.update(entityManager);
        }
        
        // Desconectar del servidor
        if (conectadoAlServidor)
        {
            desconectarDelServidor();
        }
        
        changeToScene = -1;
    }
} // namespace SCENE
