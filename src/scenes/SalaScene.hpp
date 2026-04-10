#pragma once
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../audio/FmodSoundEngine.hpp"
#include "../sys/soundsystem.hpp"
#include "Scene.hpp"
#include "../Network/shared_net/NetProtocol.h"
#include "../Network/NetworkManager.h"

#include "../GameConfig.hpp"
#include <string>
#include <vector>
#include <unordered_map>

namespace SCENE
{

    // Escena unificada para gestión de salas multijugador
    class SalaScene : public Scene
    {
      public:
        SalaScene(AUDIO::FmodSoundEngine &soundEngine, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem);
        ~SalaScene() override = default;

        void init() override;
        void initUI() override;
        void update(float deltaTime) override;
        void render() override;
        void cleanup() override;

        bool shouldChangeScene() const override { return changeToScene != -1; }
        int getNextSceneId() const override { return changeToScene; }

      private:
        enum class Estado {
            PEDIR_NOMBRE,      // Paso 1: Pedir nombre del jugador
            MENU_PRINCIPAL,    // Paso 2: Menú principal de salas
            CREAR_SALA,        // Paso 3: Crear nueva sala
            LISTAR_SALAS,      // Paso 4: Ver y unirse a salas
            EN_SALA,           // Paso 5: Dentro de una sala
            CONFIGURAR_IP      // Paso 6: Configurar IP del servidor
        };

        int changeToScene{-1};
        Estado estadoActual{Estado::PEDIR_NOMBRE};
        
        // Sistema de audio
        EntityManager entityManager;
        AUDIO::FmodSoundEngine &soundEngine;
        SYS::SoundSystem soundSystem;
        Entity *musicEntity{nullptr};

        // Datos del jugador
        std::string playerName;
        std::string serverIP{"192.168.0.28"};
        bool conectadoAlServidor{false};
        
        // IDs de elementos UI
        int nombreTextFieldId{-1};
        int continuarButtonId{-1};
        int crearSalaButtonId{-1};
        int unirseSalaButtonId{-1};
        int configurarIPButtonId{-1};
        int volverButtonId{-1};
        int iniciarJuegoButtonId{-1};
        int listoButtonId{-1};
        int salirSalaButtonId{-1};
        
        // Para crear sala
        int nombreSalaTextFieldId{-1};
        int maxJugadoresSliderId{-1};
        int salaPrivadaCheckId{-1};
        int passwordTextFieldId{-1};
        int crearSalaConfirmarId{-1};
        
        // Para listar salas
        std::vector<uint32_t> salaIdsDisponibles;
        int salaSeleccionadaIndex{-1};
        int actualizarButtonId{-1};
        std::unordered_map<int, uint32_t> salaButtonIndices; // Mapa de ID de botón -> índice de sala
        
        // Para configurar IP
        int ipTextFieldId{-1};
        int conectarButtonId{-1};
        
        // Estado de sala actual
        uint32_t salaActualId{0};
        bool esHost{false};
        bool estaListo{false};
        bool esperandoConfirmacionSala{false};
        float tiempoEsperaConfirmacion{0.0f};

        void handleInput();
        void updateEstado();
        
        // Funciones de UI por estado
        void initUIPedirNombre();
        void initUIMenuPrincipal();
        void initUICrearSala();
        void initUIListarSalas();
        void initUIEnSala();
        void initUIConfigurarIP();
        
        // Funciones de lógica
        void conectarAlServidor();
        void desconectarDelServidor();
        void actualizarListaSalas();
        void unirseASalaSeleccionada();
        void actualizarEstadoSala();
        
        // Helper functions
        void reproducirSonidoConfirmacion();
        void reproducirSonidoCancelacion();
        void mostrarError(const std::string& mensaje);
        void mostrarMensaje(const std::string& mensaje);
        void enviarKeepAlive();
    };
} // namespace SCENE
