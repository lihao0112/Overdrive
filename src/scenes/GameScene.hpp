#pragma once
#include "../ECS/EntityManager.hpp"
#include "../Models/ModelLib.h"
#include "../ECS/Entity.hpp"

#include "../sys/camarasystem.hpp"
#include "../sys/inputsystem.hpp"
#include "../sys/physicsystem.hpp"
#include "../sys/collisionsystem.hpp"
#include "../sys/prerendersystem.hpp"
#include "../sys/rendersystem.hpp"
#include "../sys/soundsystem.hpp"
#include "../sys/waypointsystem.hpp"
#include "../sys/itemsystem.hpp"
#include "../sys/AnimationSystem.hpp"
#include "../sys/seeksystem.hpp"
#include "../sys/raycastcollisionsystem.hpp"
#include "../sys/sensorialperceptionsystem.hpp"
#include "../sys/Collision_Avoidance_System.hpp"
#include "../sys/botspawnsystem.hpp"
#include "../sys/startlocksystem.hpp"
#include "../sys/transformsystem.hpp"
#include "../sys/racepositionsystem.hpp"
#include "../sys/racefinishsystem.hpp"
#include "../fachada/arbol_de_escena/arbol_de_escena.hpp"

#include "../GameConfig.hpp"
#include "../Network/NetworkManager.h"
#include <unordered_map>
#include <memory>

#include "../audio/FmodSoundEngine.hpp"
#include "../hud/hud.hpp"
#include "Scene.hpp"

namespace SCENE
{

    // Escena principal del juego con waypoints generados por mapa
    class GameScene : public Scene
    {
      public:
        GameScene(AUDIO::FmodSoundEngine& soundEngine, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem);
        ~GameScene() override;

        void init() override;
        void initUI() override;
        void update(float deltaTime) override;
        void render() override;
        void cleanup() override;

        bool shouldChangeScene() const override { return changeToScene != -1; }
        int getNextSceneId() const override { return changeToScene; }

        void applyNetworkState();
        void applyItemsUsed();
        void collectAndSendProjectileStates();
        void applyProjectileStates();
        void applyProjectileHits();
        void sendProjectileHitEvents();
        void applyProjectileState();
        void sendLocalProjectileState();

      private:
        // Managers y sistemas
        EntityManager entityManager;
        SYS::RenderSystem* renderSystemPtr;
        SYS::PreRenderSystem preRenderSystem;
        SYS::CamaraSystem camaraSystem;
        SYS::InputSystem* inputSystemPtr;
        SYS::PhysicSystem physicSystem;
        SYS::CollisionSystem collisionSystem;
        SYS::RaycastCollisionSystem raycastSystem;
        AUDIO::FmodSoundEngine& soundEngine;
        SYS::SoundSystem soundSystem;
        SYS::WaypointSystem waypointSystem;
                
        SYS::ItemSystem itemSystem;
        SYS::AnimationSystem animationSystem;
        SYS::SeekSystem seekSystem;
        SYS::SensorialPerSystem sensorialSystem;
        SYS::Collision_Avoidance_System collision_avoidance_System;
        SYS::BotSpawnSystem botSpawnSystem;
        SYS::TransformSystem transformSystem;
        SYS::RacePositionSystem racePositionSystem;
        SYS::RaceFinishSystem raceFinishSystem;

        // Entidades
        Entity *playerEntity{nullptr};
        Entity *staticEntity{nullptr};
        Entity *circuitEntity{nullptr};
        ComponentGroup waypointsEntity{}; // Entidad con waypoints generados por MapManager
        std::vector<Vector3D> checkpointPositions{};

        // Modelo cargado
        //Model loadedModel{};

        // Estado
        int changeToScene{-1};
        bool showWaypoints{false}; // Para debug
        bool showBotVision{false}; // Para ver triángulo de visión de bots
        bool waitingForPlayers{false}; // Para multiplayer, esperar a que el host inicie
        bool spawnAssignmentApplied{false}; // Spawn definitivo aplicado localmente
        bool botSpawnPending{false};        // Host espera por spawn antes de generar bots

        float raceTime{0.0f}; // Tiempo de carrera en segundos (global de escena)
        float playerFinalRaceTime{-1.0f}; // Tiempo congelado del jugador al terminar

        // Vueltas (configurable desde menu)
        int totalLaps{3};
        int currentLap{1};
        bool raceFinished{false};
        bool showReverseWarningHud{false};
        float reverseWarningAccum{0.0f};
        int finalRacePosition{1};
        int finalRaceTotalPlayers{1};
        int finishMenuSelection{0}; // Reservado para posibles opciones futuras del menu final
        SYS::StartLockSystem startLockSystem;

        ModelLib modelLib;
        HUD hud; // Sistema de HUD

        std::unique_ptr<NM::Node> sceneRoot;

        // Skybox
        bool skyboxEnabled{true};
        bool skyboxLoaded{false};
        Shader skyboxShader{};
        Model skyboxModel{};
        TextureCubemap skyboxTexture{};

        // Sincronización de proyectiles
        int projectileSyncFrameCounter{0};
        static constexpr int PROJECTILE_SYNC_INTERVAL = 3; // Enviar cada 3 frames (más frecuente)
        uint32_t localProjectileCounter{0}; // Contador para identificar proyectiles únicos

        // Registro de impactos de proyectiles
        struct ProjectileHit {
            uint32_t projectileId;
            uint32_t targetId;
            uint32_t itemId;
            uint8_t itemType;
            Vector3D hitPosition;
        };
        std::vector<ProjectileHit> recentHits;
        // Precarga progresiva de texturas HUD para evitar tirones durante carrera.
        std::vector<std::string> hudTextureWarmupQueue{};
        size_t hudTextureWarmupIndex{0};

        // Métodos privados
        void createEntities();
        void setupEntities();
        void tryApplySpawnAssignment();
        bool computeMultiplayerSpawnPositions(Vector3D &outPlayerSpawnPosition, std::vector<Vector3D> &outBotSpawnPositions);
        void applySpawnPositionToPlayer(const Vector3D &spawnPosition);
        void spawnPendingBots();
        //void createBoostPlatform();
        void resetRuntimeState();
        void loadSkybox();
        void unloadSkybox();
        void drawSkybox();
        void stopEntityPhysics(Entity &entity);
        void stopAllLocalRacers();
        void collectWaypointPositions(std::vector<Vector3D> &outWaypointPositions);
        void collectRaceStandings(const std::vector<Vector3D> &waypointPositions,
                std::vector<Vector3D> &outVehiclePositions,
                                  std::vector<int> &outVehicleLaps,
                                  std::vector<float> &outVehicleTrackDistances);

        // Motor de red (singleton)
        NetStatePacket netState{};
        std::unordered_map<uint32_t, Entity*> remotePlayers;
        std::unordered_map<uint32_t, Entity*> remoteBots;
        std::unordered_map<uint32_t, float> remotePlayerPrevProgress;
        std::unordered_map<uint32_t, int> remotePlayerLapCount;
        std::unordered_map<uint32_t, float> remoteBotPrevProgress;
        std::unordered_map<uint32_t, int> remoteBotLapCount;
        float localPlayerPrevProgress{-1.0f};
        int localPlayerLapCount{0};
        std::unordered_map<uint32_t, float> localBotPrevProgress;
        std::unordered_map<uint32_t, int> localBotLapCount;
        uint32_t localPlayerId{0};

        // Sincronización de proyectiles de red
        std::unordered_map<uint64_t, Entity*> networkProjectileMap; // key = (shooterId << 32) | projectileId

        // Interpolación de proyectiles
        struct ProjectileInterpolationState {
            Vector3D lastPosition;
            Vector3D lastVelocity;
            uint64_t lastTimestamp;
            Vector3D targetPosition;
            Vector3D targetVelocity;
            uint64_t targetTimestamp;
        };
        std::unordered_map<uint64_t, ProjectileInterpolationState> projectileInterpolationMap;

    };
} // namespace SCENE
