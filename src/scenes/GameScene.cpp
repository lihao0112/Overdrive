#include "GameScene.hpp"
#include "../UI/UI.hpp"
#include "SceneIds.h"

#include "../Map/Manager/MapManager.h"
#include "../Map/Objects/ObjectsManager.h"
#include "../cmp/raycast.hpp"
#include "../fachada/miRender.hpp"
#include "../sys/bouncing_projectile_system.hpp"
#include "../sys/projectile_system.hpp"
#include "../sys/waypointsystem.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <random>
#include <tuple>
#include <utility>

namespace
{
    std::string getPositionBadgePath(int position)
    {
        if (position < 1 || position > 12)
        {
            return {};
        }

        int lastTwo = position % 100;
        std::string suffix = "th";
        if (lastTwo < 11 || lastTwo > 13)
        {
            switch (position % 10)
            {
            case 1:
                suffix = "st";
                break;
            case 2:
                suffix = "nd";
                break;
            case 3:
                suffix = "rd";
                break;
            default:
                break;
            }
        }

        std::string path = "Assets/UI/Posicion/" + std::to_string(position) + suffix + ".png";
        if (!std::filesystem::exists(path))
        {
            return {};
        }
        return path;
    }

    std::string getVueltaImagePath(int currentLap, int totalLaps)
    {
        if (totalLaps < 1)
        {
            return {};
        }

        int lapToRender = std::clamp(currentLap, 1, totalLaps);

        std::string path = "Assets/UI/Vueltas/v" + std::to_string(totalLaps) + "/" + std::to_string(lapToRender) + "_" +
                           std::to_string(totalLaps) + ".png";
        if (!std::filesystem::exists(path))
        {
            return {};
        }
        return path;
    }

    float computeTrackProgressNormalized(const Vector3D &pos, const std::vector<Vector3D> &waypointPositions)
    {
        if (waypointPositions.size() < 2)
        {
            return 0.0f;
        }

        std::vector<float> prefixLengths(waypointPositions.size(), 0.0f);
        float totalTrackLength = 0.0f;
        for (size_t i = 0; i < waypointPositions.size(); ++i)
        {
            const Vector3D &a = waypointPositions[i];
            const Vector3D &b = waypointPositions[(i + 1) % waypointPositions.size()];

            if (i > 0)
            {
                prefixLengths[i] = totalTrackLength;
            }

            float segDx = b.x_ - a.x_;
            float segDz = b.z_ - a.z_;
            totalTrackLength += std::sqrt(segDx * segDx + segDz * segDz);
        }

        if (totalTrackLength <= 0.001f)
        {
            return 0.0f;
        }

        float bestDistSq = 0.0f;
        float bestAlong = 0.0f;
        bool hasBest = false;

        for (size_t i = 0; i < waypointPositions.size(); ++i)
        {
            const Vector3D &a = waypointPositions[i];
            const Vector3D &b = waypointPositions[(i + 1) % waypointPositions.size()];

            float abx = b.x_ - a.x_;
            float abz = b.z_ - a.z_;
            float apx = pos.x_ - a.x_;
            float apz = pos.z_ - a.z_;

            float abLenSq = abx * abx + abz * abz;
            if (abLenSq <= 0.0001f)
            {
                continue;
            }

            float t = (apx * abx + apz * abz) / abLenSq;
            t = std::clamp(t, 0.0f, 1.0f);

            float projX = a.x_ + abx * t;
            float projZ = a.z_ + abz * t;
            float dx = pos.x_ - projX;
            float dz = pos.z_ - projZ;
            float distSq = dx * dx + dz * dz;

            float segLength = std::sqrt(abLenSq);
            float along = prefixLengths[i] + segLength * t;

            if (!hasBest || distSq < bestDistSq)
            {
                bestDistSq = distSq;
                bestAlong = along;
                hasBest = true;
            }
        }

        if (!hasBest)
        {
            return 0.0f;
        }

        return std::clamp(bestAlong / totalTrackLength, 0.0f, 1.0f);
    }

    bool isPlayerDrivingReverse(const Vector3D &position, const Vector3D &velocity,
                                const std::vector<Vector3D> &waypointPositions)
    {
        if (waypointPositions.size() < 2)
        {
            return false;
        }

        const float speedX = velocity.x_;
        const float speedZ = velocity.z_;
        const float speedSq = speedX * speedX + speedZ * speedZ;

        // Evita falsas detecciones con maniobras lentas para recolocar el coche.
        if (speedSq < 16.0f)
        {
            return false;
        }

        float bestDistSq = std::numeric_limits<float>::max();
        Vector3D bestSegmentDir{0.f, 0.f, 0.f};
        bool hasBestSegment = false;

        for (size_t i = 0; i < waypointPositions.size(); ++i)
        {
            const Vector3D &a = waypointPositions[i];
            const Vector3D &b = waypointPositions[(i + 1) % waypointPositions.size()];

            float abx = b.x_ - a.x_;
            float abz = b.z_ - a.z_;
            float abLenSq = abx * abx + abz * abz;
            if (abLenSq <= 0.0001f)
            {
                continue;
            }

            float apx = position.x_ - a.x_;
            float apz = position.z_ - a.z_;
            float t = (apx * abx + apz * abz) / abLenSq;
            t = std::clamp(t, 0.0f, 1.0f);

            float projX = a.x_ + abx * t;
            float projZ = a.z_ + abz * t;
            float dx = position.x_ - projX;
            float dz = position.z_ - projZ;
            float distSq = dx * dx + dz * dz;

            if (distSq < bestDistSq)
            {
                const float invLen = 1.0f / std::sqrt(abLenSq);
                bestDistSq = distSq;
                bestSegmentDir = {abx * invLen, 0.f, abz * invLen};
                hasBestSegment = true;
            }
        }

        if (!hasBestSegment)
        {
            return false;
        }

        const float invSpeed = 1.0f / std::sqrt(speedSq);
        const float velDirX = speedX * invSpeed;
        const float velDirZ = speedZ * invSpeed;
        const float alignment = velDirX * bestSegmentDir.x_ + velDirZ * bestSegmentDir.z_;

        // Umbral más estricto para detectar avance realmente opuesto al circuito.
        return alignment < -0.55f;
    }
} // namespace

namespace SCENE
{

    GameScene::GameScene(AUDIO::FmodSoundEngine &se, SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem)
        : Scene(renderSystem, inputSystem), entityManager(), renderSystemPtr(&renderSystem), preRenderSystem(), camaraSystem(),
          inputSystemPtr(&inputSystem),
          physicSystem(), raycastSystem(), soundEngine(se), soundSystem(soundEngine), waypointSystem(), itemSystem(),
          animationSystem(), seekSystem(), modelLib(200), sensorialSystem(), botSpawnSystem(), transformSystem()
    {
        // Reservar espacio para entidades
        modelLib.LoadAll();
    }

    GameScene::~GameScene() { cleanup(); }

    void GameScene::resetRuntimeState()
    {
        totalLaps = std::clamp(GameConfig::raceLapCount, 1, 5);
        raceTime = 0.0f;
        playerFinalRaceTime = -1.0f;
        currentLap = 1;
        raceFinished = false;
        showReverseWarningHud = false;
        reverseWarningAccum = 0.0f;
        finalRacePosition = 1;
        finalRaceTotalPlayers = 1;
        finishMenuSelection = 0;
        startLockSystem.reset();
        raceFinishSystem.reset();
        hud.resetLaps();
        hudTextureWarmupQueue.clear();
        hudTextureWarmupIndex = 0;
        spawnAssignmentApplied = false;
        botSpawnPending = false;
        remotePlayerPrevProgress.clear();
        remotePlayerLapCount.clear();
        remoteBotPrevProgress.clear();
        remoteBotLapCount.clear();
        localPlayerPrevProgress = -1.0f;
        localPlayerLapCount = 0;
        localBotPrevProgress.clear();
        localBotLapCount.clear();

        // Borrar los boost de velocidad acumulados
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponent<CMP::physic>())
                {
                    auto *phys = entityManager.physics_comp.Get(&en);
                    phys->speed_booster_stacks = 0;
                    phys->maxSpeed = phys->base_max_speed;
                }
            });
    }

    void GameScene::stopEntityPhysics(Entity &entity)
    {
        CMP::physic *phys = entityManager.physics_comp.Get(&entity);
        if (!phys)
        {
            return;
        }

        phys->speed = {0.f, 0.f, 0.f};
        phys->force = {0.f, 0.f, 0.f};
        phys->acceleration = {0.f, 0.f, 0.f};
        phys->moveForce = 0.f;
        phys->rotationDelta = 0.f;
        phys->currentTurn = 0.f;
        phys->brake = true;
    }

    void GameScene::stopAllLocalRacers()
    {
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (!en.HasComponent<CMP::physic>())
                {
                    return;
                }
                bool isPlayer = (&en == playerEntity);
                bool isBot = en.HasComponent<CMP::waypoint_follower>();
                if (!isPlayer && !isBot)
                {
                    return;
                }

                stopEntityPhysics(en);
            });
    }

    void GameScene::collectWaypointPositions(std::vector<Vector3D> &outWaypointPositions)
    {
        outWaypointPositions.clear();
        outWaypointPositions.reserve(waypointsEntity.components.size());
        for (auto &key : waypointsEntity.components)
        {
            const CMP::waypoint *wp = entityManager.waypoint_comp.GetByKey(&key);
            if (wp)
            {
                outWaypointPositions.push_back(wp->position);
            }
        }
    }

    void GameScene::collectRaceStandings(const std::vector<Vector3D> &waypointPositions, std::vector<Vector3D> &outVehiclePositions,
                                         std::vector<int> &outVehicleLaps, std::vector<float> &outVehicleTrackDistances)
    {
        outVehiclePositions.clear();
        outVehicleLaps.clear();
        outVehicleTrackDistances.clear();

        outVehiclePositions.reserve(2 + remotePlayers.size() + remoteBots.size());
        outVehicleLaps.reserve(2 + remotePlayers.size() + remoteBots.size());
        outVehicleTrackDistances.reserve(2 + remotePlayers.size() + remoteBots.size());

        if (CMP::physic *playerPhys = entityManager.physics_comp.Get(playerEntity); playerPhys)
        {
            int lapForRanking = std::max(0, currentLap - 1);

            if (!waypointPositions.empty())
            {
                float progress = computeTrackProgressNormalized(playerPhys->position, waypointPositions);

                if (localPlayerPrevProgress >= 0.0f)
                {
                    if (localPlayerPrevProgress > 0.85f && progress < 0.15f)
                    {
                        if (hud.hasCompletedValidLap())
                        {
                            ++localPlayerLapCount;
                        }
                        else
                        {
                            // Forzar incremento si el HUD no lo reconoce pero el progreso indica una vuelta completada
                            ++localPlayerLapCount;
                        }
                    }
                    else if (localPlayerPrevProgress < 0.15f && progress > 0.85f && localPlayerLapCount > 0)
                    {
                        --localPlayerLapCount;
                    }
                }

                localPlayerPrevProgress = progress;

                if (std::abs(localPlayerLapCount - lapForRanking) > 1)
                {
                    localPlayerLapCount = lapForRanking;
                }
                lapForRanking = std::max(0, localPlayerLapCount);
            }

            outVehiclePositions.push_back(playerPhys->position);
            outVehicleLaps.push_back(lapForRanking);
            outVehicleTrackDistances.push_back(-1.0f);
        }

        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (!en.HasComponentPair<CMP::waypoint_follower, CMP::physic>())
                {
                    return;
                }
                if (CMP::physic *botPhys = entityManager.physics_comp.Get(&en); botPhys)
                {
                    int botLapForRanking = raceFinishSystem.getBotLapCount(en.id);

                    if (!waypointPositions.empty())
                    {
                        const uint32_t botId = static_cast<uint32_t>(en.id);
                        float progress = computeTrackProgressNormalized(botPhys->position, waypointPositions);
                        auto prevIt = localBotPrevProgress.find(botId);
                        if (prevIt != localBotPrevProgress.end())
                        {
                            int &laps = localBotLapCount[botId];
                            float prevProgress = prevIt->second;
                            if (prevProgress > 0.85f && progress < 0.15f)
                            {
                                ++laps;
                            }
                            else if (prevProgress < 0.15f && progress > 0.85f && laps > 0)
                            {
                                --laps;
                            }
                        }

                        localBotPrevProgress[botId] = progress;

                        if (std::abs(localBotLapCount[botId] - botLapForRanking) > 1)
                        {
                            localBotLapCount[botId] = botLapForRanking;
                        }

                        botLapForRanking = std::max(0, localBotLapCount[botId]);
                    }

                    outVehiclePositions.push_back(botPhys->position);
                    outVehicleLaps.push_back(botLapForRanking);
                    outVehicleTrackDistances.push_back(-1.0f);
                }
            });

        for (const auto &entry : remotePlayers)
        {
            const uint32_t remoteId = entry.first;
            if (Entity *remote = entry.second; remote)
            {
                if (CMP::physic *remotePhys = entityManager.physics_comp.Get(remote); remotePhys)
                {
                    int remoteLap = 0;
                    if (!waypointPositions.empty())
                    {
                        float progress = computeTrackProgressNormalized(remotePhys->position, waypointPositions);
                        auto prevIt = remotePlayerPrevProgress.find(remoteId);
                        if (prevIt != remotePlayerPrevProgress.end())
                        {
                            int &laps = remotePlayerLapCount[remoteId];
                            float prevProgress = prevIt->second;
                            if (prevProgress > 0.85f && progress < 0.15f)
                            {
                                ++laps;
                            }
                            else if (prevProgress < 0.15f && progress > 0.85f && laps > 0)
                            {
                                --laps;
                            }
                        }
                        remotePlayerPrevProgress[remoteId] = progress;
                        remoteLap = std::max(0, remotePlayerLapCount[remoteId]);
                    }

                    outVehiclePositions.push_back(remotePhys->position);
                    outVehicleLaps.push_back(remoteLap);
                    outVehicleTrackDistances.push_back(-1.0f);
                }
            }
        }

        for (const auto &entry : remoteBots)
        {
            const uint32_t remoteBotId = entry.first;
            if (Entity *remoteBot = entry.second; remoteBot)
            {
                if (CMP::physic *remoteBotPhys = entityManager.physics_comp.Get(remoteBot); remoteBotPhys)
                {
                    int remoteLap = 0;
                    if (!waypointPositions.empty())
                    {
                        float progress = computeTrackProgressNormalized(remoteBotPhys->position, waypointPositions);
                        auto prevIt = remoteBotPrevProgress.find(remoteBotId);
                        if (prevIt != remoteBotPrevProgress.end())
                        {
                            int &laps = remoteBotLapCount[remoteBotId];
                            float prevProgress = prevIt->second;
                            if (prevProgress > 0.85f && progress < 0.15f)
                            {
                                ++laps;
                            }
                            else if (prevProgress < 0.15f && progress > 0.85f && laps > 0)
                            {
                                --laps;
                            }
                        }
                        remoteBotPrevProgress[remoteBotId] = progress;
                        remoteLap = std::max(0, remoteBotLapCount[remoteBotId]);
                    }

                    outVehiclePositions.push_back(remoteBotPhys->position);
                    outVehicleLaps.push_back(remoteLap);
                    outVehicleTrackDistances.push_back(-1.0f);
                }
            }
        }
    }

    void GameScene::init()
    {
        // Resetear estado runtime de carrera
        resetRuntimeState();
        createEntities();
        setupEntities();
        initUI();
        sceneRoot = std::make_unique<NM::Node>(nullptr);
        transformSystem.setSceneRoot(sceneRoot.get());

        // Evento de inicio de juego: "Salida" (se dispara al entrar en la escena)
        {
            Entity *sfxStart = entityManager.AddEntity();
            entityManager.sound_comp.Add(sfxStart,
                                         CMP::sound{.sound_id = "sfx_start", .volume = 1.0f, .is3d = false, .playOnStart = true});
        }

        if (GameConfig::mode == GameMode::Multiplayer)
        {
            std::cout << "[GAME] Starting multiplayer - " << GameConfig::serverIP << ":" << GameConfig::serverPort << "\n";
            NetworkManager::GetInstance().Connect(GameConfig::serverIP.c_str(), GameConfig::serverPort);

            // Esperar a que el host inicie la carrera
            waitingForPlayers = true;

            if (GameConfig::isHost)
            {
                std::cout << "[HOST] Ready to start race. Use lobby to start.\n";
            }
            else
            {
                std::cout << "[CLIENT] Connected! Waiting for host to start race...\n";
            }
        }

        std::cout << "[DEBUG] mode=" << (int) GameConfig::mode << " isHost=" << GameConfig::isHost << "\n";

        renderSystemPtr->LoadSkybox("Assets/pipelineRendering/skybox.vert", "Assets/pipelineRendering/skybox.frag",
                                 "Assets/skybox/skybox.png");

        // Precarga progresiva: evita picos al cargar badges de posicion/vuelta en mitad de carrera.
        for (int pos = 1; pos <= 12; ++pos)
        {
            const std::string path = getPositionBadgePath(pos);
            if (!path.empty())
            {
                hudTextureWarmupQueue.push_back(path);
            }
        }

        for (int lap = 1; lap <= totalLaps; ++lap)
        {
            const std::string path = getVueltaImagePath(lap, totalLaps);
            if (!path.empty())
            {
                hudTextureWarmupQueue.push_back(path);
            }
        }
    }

    void GameScene::initUI() { UI::Clear(); }

    void GameScene::createEntities()
    {
        // Crear entidades similares al ejemplo proporcionado
        playerEntity = entityManager.AddEntity();
        staticEntity = entityManager.AddEntity();
        circuitEntity = entityManager.AddEntity();
        
        // Determinar seed para generación de mapa
        uint32_t seed = 0;
        if (GameConfig::mode == GameMode::Multiplayer) {
            seed = GameConfig::mapSeed;
        }
        
        MapManager mapM = MapManager({0, 0}, {12, 12}, seed);
        waypointsEntity = mapM.Load(entityManager, modelLib, GameConfig::mapId);
        // entityManager.circuit_comp.Add(circuitEntity, CMP::circuit("defaultCircuit", ""));
        ObjectsManager objsM = ObjectsManager(mapM.roadPath, mapM.roadPathWidth, seed);
        objsM.Instantiate(entityManager, modelLib);
        checkpointPositions = mapM.checkpointsPositions;
    }

    void GameScene::setupEntities()
    {
        NM::Modelo &cubeModel = modelLib.Get("Mustang")->model;

        Vector3D spawnPosition = checkpointPositions[0] + Vector3D(25, 0, 0);
        bool spawnReady = false;
        Vector3D playerSpawnPosition;
        std::vector<Vector3D> botSpawnPositions;

        SYS::BotSpawnConfig botSpawnConfig{};
        botSpawnConfig.basePosition = spawnPosition;
        botSpawnConfig.baseRotation = -90.0f;
        botSpawnConfig.botsPerRow = 3;
        botSpawnConfig.spacingX = 10.0f;
        botSpawnConfig.spacingZ = 12.0f;

        constexpr int rows = 4;
        constexpr int cols = 3;
        constexpr int totalSlots = rows * cols;

        int raceCarCount = GameConfig::raceCarCount;
        if (raceCarCount <= 0)
            raceCarCount = totalSlots;

        int occupiedCount = std::min(raceCarCount, totalSlots);

        std::vector<Vector3D> spawnPositions;
        spawnPositions.reserve(static_cast<size_t>(occupiedCount));

        for (int row = 0; row < rows; ++row)
        {
            for (int col = 0; col < cols; ++col)
            {
                if (static_cast<int>(spawnPositions.size()) >= occupiedCount)
                    break;

                float x = spawnPosition.x_ + row * 12.0f + col * 6.0f;
                float z = spawnPosition.z_ + 12.0f + col * -12.0f;

                spawnPositions.push_back({x, spawnPosition.y_, z});
            }
        }

        if (GameConfig::mode == GameMode::Multiplayer)
        {
            spawnReady = computeMultiplayerSpawnPositions(playerSpawnPosition, botSpawnPositions);
            if (!spawnReady)
            {
                playerSpawnPosition = spawnPosition;
                if (GameConfig::isHost)
                {
                    botSpawnPending = true;
                    botSpawnConfig.botCount = occupiedCount - 1;
                }
            }
            else
            {
                spawnAssignmentApplied = true;
                botSpawnConfig.botCount = static_cast<int>(botSpawnPositions.size());
            }
        }
        else
        {
            std::random_device rd;
            uint32_t spawnSeed = rd();
            std::mt19937 rng(spawnSeed);
            std::shuffle(spawnPositions.begin(), spawnPositions.end(), rng);

            playerSpawnPosition = spawnPositions.front();
            for (size_t i = 1; i < spawnPositions.size(); ++i)
            {
                botSpawnPositions.push_back(spawnPositions[i]);
            }
            botSpawnConfig.botCount = static_cast<int>(botSpawnPositions.size());
        }

        CMP::render render_cmp =
            CMP::render{.model{&cubeModel}, .scale{1.f, 1.f, 1.f}, .color{0xFFA500FF}, .position{playerSpawnPosition}};

        CMP::camara camera_cmp = CMP::camara{.position{0.f, 3.5f, -8.0f}, .target{0.f, 1.5f, 5.0f}, .up{0.f, 1.f, 0.f}, .fovy{60.0f}};

        CMP::input input_cmp{};

        CMP::physic physic_cmp = CMP::physic{.position = playerSpawnPosition,
                                             .axis_of_rotation = {0.f, 1.f, 0.f},
                                             .speed = {0.f, 0.f, 0.f},
                                             .acceleration = {0.f, 0.f, 0.f},
                                             .force = {0.f, 0.f, 0.f},
                                             .rotation = botSpawnConfig.baseRotation,
                                             .friction = .5f,
                                             .mass = 1.0f,
                                             .maxSpeed = 82.0f,
                                             .turnSpeed = 1.0f,
                                             .turnInertia = 0.2f,
                                             .currentTurn = 0.f};

        CMP::colision collision_cmp = CMP::colision{
            .collisionRadiusX = 1.6f, .collisionRadiusY = 0.8f, .collisionRadiusZ = 3.0f, .colliderOffset = {0.f, 1.f, 1.7f}};

        botSpawnConfig.botCount = static_cast<int>(botSpawnPositions.size());
        botSpawnConfig.allowedSlotIndices.clear();

        //CMP::Inventory *inventory_cmp =
         //   entityManager.inventory_comp.GetByKey(entityManager.inventory_comp.Add(playerEntity, CMP::Inventory()));

        auto speed_boost = DATA::ItemLibrary::create_speed_boost();
        auto immobilizer_missile = DATA::ItemLibrary::create_immobilizer_missile();
        auto bouncing_debuff = DATA::ItemLibrary::create_bouncing_debuff();

        //SYS::ItemSystem::add_item_to_inventory(*inventory_cmp, speed_boost);
        //SYS::ItemSystem::add_item_to_inventory(*inventory_cmp, immobilizer_missile);
        //SYS::ItemSystem::add_item_to_inventory(*inventory_cmp, bouncing_debuff);

        CMP::sound sound_cmp =
            CMP::sound{.sound_id = "game_music", .volume = 0.8f, .pitch = 1.0f, .loop = true, .is3d = false, .playOnStart = true};

        entityManager.render_comp.Add(playerEntity, render_cmp);
        entityManager.physics_comp.Add(playerEntity, physic_cmp);
        entityManager.transform_comp.Add(playerEntity, CMP::transform{});
        entityManager.collision_comp.Add(playerEntity, collision_cmp);
        entityManager.camera_comp.Add(playerEntity, camera_cmp);
        entityManager.input_comp.Add(playerEntity, std::move(input_cmp));
        entityManager.sound_comp.Add(playerEntity, sound_cmp);

        // Generar bots según el modo de juego
        if (botSpawnConfig.botCount > 0)
        {
            if (GameConfig::mode == GameMode::Singleplayer)
            {
                // Singleplayer: generar bots locales
                botSpawnSystem.spawnBots(entityManager, waypointsEntity, staticEntity, cubeModel, botSpawnConfig, botSpawnPositions);
            }
            else if (GameConfig::mode == GameMode::Multiplayer && GameConfig::isHost)
            {
                if (spawnAssignmentApplied)
                {
                    // Multiplayer host: generar bots locales solo después de tener el spawn definitivo
                    botSpawnSystem.spawnBots(entityManager, waypointsEntity, staticEntity, cubeModel, botSpawnConfig, botSpawnPositions);
                }
                else
                {
                    botSpawnPending = true;
                }
            }
            // Multiplayer client: no generar bots locales, se recibirán por red
        }
    }

    void GameScene::applySpawnPositionToPlayer(const Vector3D &spawnPosition)
    {
        if (!playerEntity)
            return;

        if (CMP::physic *phys = entityManager.physics_comp.Get(playerEntity); phys)
        {
            phys->position = spawnPosition;
            phys->speed = {0.f, 0.f, 0.f};
            phys->force = {0.f, 0.f, 0.f};
            phys->acceleration = {0.f, 0.f, 0.f};
        }

        if (CMP::render *renderCmp = entityManager.render_comp.Get(playerEntity); renderCmp)
        {
            renderCmp->position = spawnPosition;
        }

        if (CMP::transform *transformCmp = entityManager.transform_comp.Get(playerEntity); transformCmp)
        {
            transformCmp->localPosition = spawnPosition;
        }
    }

    bool GameScene::computeMultiplayerSpawnPositions(Vector3D &outPlayerSpawnPosition, std::vector<Vector3D> &outBotSpawnPositions)
    {
        if (!NetworkManager::GetInstance().HasLocalPlayerId())
            return false;

        const auto &roomUpdate = NetworkManager::GetInstance().GetRoomUpdate();
        if (roomUpdate.roomInfo.roomId == 0 || roomUpdate.roomInfo.playerCount == 0)
            return false;

        if (checkpointPositions.empty())
            return false;

        uint32_t localPlayerId = NetworkManager::GetInstance().GetLocalPlayerId();
        const Vector3D spawnAnchor = checkpointPositions[0] + Vector3D(25, 0, 0);

        constexpr int rows = 4;
        constexpr int cols = 3;
        constexpr int totalSlots = rows * cols;

        int raceCarCount = GameConfig::raceCarCount;
        if (raceCarCount <= 0)
            raceCarCount = totalSlots;

        int occupiedCount = std::min(raceCarCount, totalSlots);
        std::vector<Vector3D> spawnPositions;
        spawnPositions.reserve(static_cast<size_t>(occupiedCount));

        for (int row = 0; row < rows; ++row)
        {
            for (int col = 0; col < cols; ++col)
            {
                if (static_cast<int>(spawnPositions.size()) >= occupiedCount)
                    break;

                float x = spawnAnchor.x_ + row * 12.0f + col * 6.0f;
                float z = spawnAnchor.z_ + 12.0f + col * -12.0f;
                spawnPositions.push_back({x, spawnAnchor.y_, z});
            }
        }

        int slotIndex = -1;
        for (uint32_t i = 0; i < roomUpdate.roomInfo.playerCount; ++i)
        {
            if (roomUpdate.roomInfo.players[i].playerId == localPlayerId)
            {
                slotIndex = static_cast<int>(i);
                break;
            }
        }

        if (slotIndex < 0)
        {
            std::vector<uint32_t> sortedIds;
            sortedIds.reserve(roomUpdate.roomInfo.playerCount);
            for (uint32_t i = 0; i < roomUpdate.roomInfo.playerCount; ++i)
            {
                sortedIds.push_back(roomUpdate.roomInfo.players[i].playerId);
            }
            std::sort(sortedIds.begin(), sortedIds.end());
            auto it = std::find(sortedIds.begin(), sortedIds.end(), localPlayerId);
            if (it == sortedIds.end())
                return false;
            slotIndex = static_cast<int>(std::distance(sortedIds.begin(), it));
        }

        if (spawnPositions.empty())
            return false;

        size_t index = static_cast<size_t>(slotIndex) % spawnPositions.size();
        outPlayerSpawnPosition = spawnPositions[index];
        outBotSpawnPositions.clear();
        for (size_t i = 0; i < spawnPositions.size(); ++i)
        {
            if (i == index)
                continue;
            outBotSpawnPositions.push_back(spawnPositions[i]);
        }

        return true;
    }

    void GameScene::spawnPendingBots()
    {
        if (!botSpawnPending || !GameConfig::isHost)
            return;

        Vector3D playerSpawnPosition;
        std::vector<Vector3D> botSpawnPositions;
        if (!computeMultiplayerSpawnPositions(playerSpawnPosition, botSpawnPositions))
            return;

        botSpawnPending = false;

        SYS::BotSpawnConfig botSpawnConfig{};
        botSpawnConfig.basePosition = checkpointPositions.empty() ? Vector3D(0, 0, 0) : checkpointPositions[0] + Vector3D(25, 0, 0);
        botSpawnConfig.baseRotation = -90.0f;
        botSpawnConfig.botsPerRow = 3;
        botSpawnConfig.spacingX = 10.0f;
        botSpawnConfig.spacingZ = 12.0f;
        botSpawnConfig.botCount = static_cast<int>(botSpawnPositions.size());
        botSpawnConfig.allowedSlotIndices.clear();

        botSpawnSystem.spawnBots(entityManager, waypointsEntity, staticEntity, modelLib.Get("Mustang")->model, botSpawnConfig, botSpawnPositions);
    }

    void GameScene::tryApplySpawnAssignment()
    {
        if (spawnAssignmentApplied)
            return;

        if (GameConfig::mode != GameMode::Multiplayer)
            return;

        Vector3D playerSpawnPosition;
        std::vector<Vector3D> botSpawnPositions;
        if (!computeMultiplayerSpawnPositions(playerSpawnPosition, botSpawnPositions))
            return;

        applySpawnPositionToPlayer(playerSpawnPosition);
        spawnAssignmentApplied = true;

        if (GameConfig::isHost)
        {
            spawnPendingBots();
        }

        std::cout << "[GAME] Spawn assignment applied at (" << playerSpawnPosition.x_ << ", " << playerSpawnPosition.y_ << ", " << playerSpawnPosition.z_ << ")\n";
    }

    void GameScene::update(float deltaTime [[maybe_unused]])
    {
        bool startMoveUnlocked = startLockSystem.update(entityManager, playerEntity, deltaTime);

        // Solo mostrar cuenta atrás visual, sin reproducir sonidos
        // (Se mantiene la lógica para resetear el flag de sonido para consistencia interna)
        if (!startLockSystem.isUnlocked() && startLockSystem.shouldPlayCountdownSound())
        {
            std::string countdownText = startLockSystem.getCountdownText();
            // Solo mostrar visualmente, no reproducir sonido
            std::cout << "[GAME] Countdown display: " << countdownText << "\n";
            startLockSystem.resetSoundFlag();
        }

        // =========================
        // NETWORK UPDATE
        // =========================
        if (GameConfig::mode == GameMode::Multiplayer)
        {
            // Limpiar registro de impactos de proyectiles
            SYS::ProjectileSystem::clearRecentImpacts();

            NetworkManager::GetInstance().Update(deltaTime);

            if (NetworkManager::GetInstance().HasLocalPlayerId())
                localPlayerId = NetworkManager::GetInstance().GetLocalPlayerId();

            if (!spawnAssignmentApplied)
            {
                tryApplySpawnAssignment();
            }

            // Verificar si la carrera ha comenzado
            if (waitingForPlayers)
            {
                auto &lobbyState = NetworkManager::GetInstance().GetLobbyState();
                if (lobbyState.raceStarted)
                {
                    waitingForPlayers = false;
                    std::cout << "[GAME] Race started by host! Starting now...\n";

                    // Sonido de inicio
                    Entity *sfxEntity = entityManager.AddEntity();
                    CMP::sound sound_cmp = CMP::sound{.sound_id = "sfx_start", .volume = 1.0f, .is3d = false, .playOnStart = true};
                    entityManager.sound_comp.Add(sfxEntity, sound_cmp);
                }
            }
        }

        // =========================
        // INPUT & MENÚ
        // =========================
        CMP::Inventory *inventory = entityManager.inventory_comp.Get(playerEntity);

        if (inputSystemPtr->keyPressed(CMP::input{}.teclas->getKeyEsc()))
            changeToScene = SCENE_MENU;

        if (raceFinished)
        {
            if (inputSystemPtr->keyJustPressed(CMP::input{}.teclas->getKeyEnter()))
            {
                changeToScene = SCENE_MENU;
            }

            return;
        }

        // Actualizar cronometro de carrera solo cuando empieza realmente la salida.
        if (startMoveUnlocked && deltaTime > 0.0f)
        {
            raceTime += deltaTime;
        }

        if (inputSystemPtr->keyJustPressed(CMP::input{}.teclas->getKeyY()))
            showWaypoints = !showWaypoints;

        if (inputSystemPtr->keyJustPressed(CMP::input{}.teclas->getKeyR()))
        {
            raycastSystem.toggleVisualization();
            collisionSystem.toggleVisualization();
            showBotVision = !showBotVision;
        }

        // =========================
        // ITEM INPUT HANDLING
        // =========================
        if (inventory)
        {
            // Tecla I para recoger items cercanos
            if (inputSystemPtr->keyJustPressed(CMP::input{}.teclas->getKeyI()))
            {
                // Lógica para recoger items cercanos
                // Esto debería activar el sistema de pickup
                std::cout << "[GAME] Tecla I presionada - Intentando recoger items cercanos\n";
            }

            // Teclas 1, 2, 3 para usar items en los slots correspondientes
            if (inputSystemPtr->keyJustPressed(CMP::input{}.teclas->getKeyOne()))
            {
                if (inventory->items.size() > 0)
                {
                    SYS::ItemSystem::select_slot(*inventory, 0);
                    CMP::Item &item = inventory->items[0];
                    Entity *projectile = SYS::ItemUsageSystem::use_item_with_projectile(entityManager, playerEntity, item);
                    std::cout << "[GAME] Usando item en slot 1\n";

                    // Enviar información del item al servidor (multiplayer)
                    if (GameConfig::mode == GameMode::Multiplayer && NetworkManager::GetInstance().HasLocalPlayerId())
                    {
                        CMP::physic *phys = entityManager.physics_comp.Get(playerEntity);
                        if (phys)
                        {
                            NetItemUsedPacket itemPkt{};
                            itemPkt.playerId = NetworkManager::GetInstance().GetLocalPlayerId();
                            itemPkt.itemId = item.id;
                            itemPkt.itemType = static_cast<uint8_t>(item.type);
                            itemPkt.posX = phys->position.x_;
                            itemPkt.posY = phys->position.y_;
                            itemPkt.posZ = phys->position.z_;
                            // Dirección de salida (hacia adelante según rotación)
                            itemPkt.dirX = std::sin(phys->rotation);
                            itemPkt.dirY = 0.0f;
                            itemPkt.dirZ = std::cos(phys->rotation);

                            if (projectile)
                            {
                                itemPkt.projectileEntityId = projectile->id;
                                uint64_t key = (static_cast<uint64_t>(itemPkt.playerId) << 32) | itemPkt.projectileEntityId;
                                networkProjectileMap[key] = projectile;
                            }

                            NetworkManager::GetInstance().SendItemUsed(itemPkt);
                        }
                    }
                }
            }

            if (inputSystemPtr->keyJustPressed(CMP::input{}.teclas->getKeyTwo()))
            {
                if (inventory->items.size() > 1)
                {
                    SYS::ItemSystem::select_slot(*inventory, 1);
                    CMP::Item &item = inventory->items[1];
                    Entity *projectile = SYS::ItemUsageSystem::use_item_with_projectile(entityManager, playerEntity, item);
                    std::cout << "[GAME] Usando item en slot 2\n";

                    // Enviar información del item al servidor (multiplayer)
                    if (GameConfig::mode == GameMode::Multiplayer && NetworkManager::GetInstance().HasLocalPlayerId())
                    {
                        CMP::physic *phys = entityManager.physics_comp.Get(playerEntity);
                        if (phys)
                        {
                            NetItemUsedPacket itemPkt{};
                            itemPkt.playerId = NetworkManager::GetInstance().GetLocalPlayerId();
                            itemPkt.itemId = item.id;
                            itemPkt.itemType = static_cast<uint8_t>(item.type);
                            itemPkt.posX = phys->position.x_;
                            itemPkt.posY = phys->position.y_;
                            itemPkt.posZ = phys->position.z_;
                            itemPkt.dirX = std::sin(phys->rotation);
                            itemPkt.dirY = 0.0f;
                            itemPkt.dirZ = std::cos(phys->rotation);

                            if (projectile)
                            {
                                itemPkt.projectileEntityId = projectile->id;
                                uint64_t key = (static_cast<uint64_t>(itemPkt.playerId) << 32) | itemPkt.projectileEntityId;
                                networkProjectileMap[key] = projectile;
                            }

                            NetworkManager::GetInstance().SendItemUsed(itemPkt);
                        }
                    }
                }
            }

            if (inputSystemPtr->keyJustPressed(CMP::input{}.teclas->getKeyThree()))
            {
                if (inventory->items.size() > 2)
                {
                    SYS::ItemSystem::select_slot(*inventory, 2);
                    CMP::Item &item = inventory->items[2];
                    Entity *projectile = SYS::ItemUsageSystem::use_item_with_projectile(entityManager, playerEntity, item);
                    std::cout << "[GAME] Usando item en slot 3\n";

                    // Enviar información del item al servidor (multiplayer)
                    if (GameConfig::mode == GameMode::Multiplayer && NetworkManager::GetInstance().HasLocalPlayerId())
                    {
                        CMP::physic *phys = entityManager.physics_comp.Get(playerEntity);
                        if (phys)
                        {
                            NetItemUsedPacket itemPkt{};
                            itemPkt.playerId = NetworkManager::GetInstance().GetLocalPlayerId();
                            itemPkt.itemId = item.id;
                            itemPkt.itemType = static_cast<uint8_t>(item.type);
                            itemPkt.posX = phys->position.x_;
                            itemPkt.posY = phys->position.y_;
                            itemPkt.posZ = phys->position.z_;
                            itemPkt.dirX = std::sin(phys->rotation);
                            itemPkt.dirY = 0.0f;
                            itemPkt.dirZ = std::cos(phys->rotation);

                            if (projectile)
                            {
                                itemPkt.projectileEntityId = projectile->id;
                                uint64_t key = (static_cast<uint64_t>(itemPkt.playerId) << 32) | itemPkt.projectileEntityId;
                                networkProjectileMap[key] = projectile;
                            }

                            NetworkManager::GetInstance().SendItemUsed(itemPkt);
                        }
                    }
                }
            }
        }

        // =========================
        // ENVÍO ESTADO AL SERVER
        // =========================
        if (GameConfig::mode == GameMode::Multiplayer)
        {
            if (!spawnAssignmentApplied)
            {
                static int waitSpawnCounter = 0;
                if (waitSpawnCounter++ % 120 == 0)
                {
                    std::cout << "[GAME] Waiting for spawn assignment before sending player state...\n";
                }
            }
            else if (NetworkManager::GetInstance().HasLocalPlayerId())
            {
                CMP::physic *phys = entityManager.physics_comp.Get(playerEntity);

                if (phys)
                {
                    NetPlayerUpdatePacket pkt{};
                    pkt.playerId = NetworkManager::GetInstance().GetLocalPlayerId();

                    pkt.px = phys->position.x_;
                    pkt.py = phys->position.y_;
                    pkt.pz = phys->position.z_;

                    pkt.vx = phys->speed.x_;
                    pkt.vy = phys->speed.y_;
                    pkt.vz = phys->speed.z_;

                    pkt.rotation = phys->rotation;

                    NetworkManager::GetInstance().SendPlayerState(pkt);

                    // Debug: loggear cada 60 frames (1 segundo a 60fps)
                    static int frameCounter = 0;
                    if (frameCounter++ % 60 == 0)
                    {
                        std::cout << "[GAME] Sending player state with ID=" << pkt.playerId << " pos=(" << pkt.px << "," << pkt.py
                                  << "," << pkt.pz << ")\n";
                    }
                }
            }
            else
            {
                // Debug: loggear que estamos esperando ID
                static int waitCounter = 0;
                if (waitCounter++ % 120 == 0) // Cada 2 segundos
                {
                    std::cout << "[GAME] Waiting for playerId from server...\n";
                }
            }
        }

        // =========================
        // IA SOLO HOST O SINGLE
        // =========================
        bool isHostSimulation =
            (GameConfig::mode == GameMode::Singleplayer) || (GameConfig::mode == GameMode::Multiplayer && GameConfig::isHost);

        if (isHostSimulation && startMoveUnlocked)
        {
            waypointSystem.update(entityManager, waypointsEntity);
            seekSystem.update(entityManager);
            sensorialSystem.update(entityManager);
            collision_avoidance_System.update(entityManager);
        }

        // =========================
        // INPUT LOCAL Y FÍSICA
        // =========================
        // Permitimos input siempre para poder cambiar camara/vista durante la cuenta atras.
        inputSystemPtr->update(entityManager);

        // Bloquear movimiento de jugador y bots hasta el inicio real, sin bloquear controles de vista.
        if (!startMoveUnlocked)
        {
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (!en.HasComponent<CMP::physic>())
                    {
                        return;
                    }

                    bool isPlayer = (&en == playerEntity);
                    bool isBot = en.HasComponent<CMP::waypoint_follower>();
                    if (!isPlayer && !isBot)
                    {
                        return;
                    }
                    stopEntityPhysics(en);
                });
        }

        // Coches que ya terminaron no deben seguir moviendose durante la cuenta atras final.
        if (startMoveUnlocked && raceFinishSystem.hasFinishedRacers())
        {
            entityManager.entities.ForEach(
                [&](Entity &en)
                {
                    if (!en.HasComponent<CMP::physic>())
                    {
                        return;
                    }

                    bool freezePlayer = (&en == playerEntity) && raceFinishSystem.isPlayerFinished();
                    bool freezeBot = en.HasComponent<CMP::waypoint_follower>() && raceFinishSystem.isBotFinished(en.id);
                    if (!freezePlayer && !freezeBot)
                    {
                        return;
                    }
                    stopEntityPhysics(en);
                });
        }

        if (GameConfig::mode == GameMode::Multiplayer && !spawnAssignmentApplied)
        {
            stopAllLocalRacers();
        }

        physicSystem.update(entityManager, deltaTime);
        transformSystem.update(entityManager, deltaTime);

        // El aviso de "Reverse!" se activa solo si persiste en sentido contrario
        // durante un tiempo corto, evitando falsos positivos al tocar S brevemente.
        bool reverseDetectedNow = false;
        if (startMoveUnlocked && !raceFinished && playerEntity && !waypointsEntity.components.empty())
        {
            if (CMP::physic *playerPhys = entityManager.physics_comp.Get(playerEntity); playerPhys)
            {
                std::vector<Vector3D> reverseCheckWaypoints;
                collectWaypointPositions(reverseCheckWaypoints);
                reverseDetectedNow = isPlayerDrivingReverse(playerPhys->position, playerPhys->speed, reverseCheckWaypoints);
            }
        }

        if (reverseDetectedNow)
        {
            reverseWarningAccum += std::max(0.0f, deltaTime);
        }
        else
        {
            reverseWarningAccum = std::max(0.0f, reverseWarningAccum - std::max(0.0f, deltaTime) * 2.5f);
        }
        showReverseWarningHud = (reverseWarningAccum >= 0.45f);

        auto finalizeRaceNow = [&]()
        {
            std::vector<Vector3D> wpPositions;
            collectWaypointPositions(wpPositions);

            std::vector<Vector3D> raceVehiclePositions;
            std::vector<int> vehicleLaps;
            std::vector<float> vehicleTrackDistances;
            collectRaceStandings(wpPositions, raceVehiclePositions, vehicleLaps, vehicleTrackDistances);

            finalRaceTotalPlayers = racePositionSystem.calculateTotalPlayers(raceVehiclePositions);
            if (CMP::physic *playerPhys = entityManager.physics_comp.Get(playerEntity); playerPhys)
            {
                finalRacePosition = racePositionSystem.calculateRacePositionWithLaps(playerPhys->position, raceVehiclePositions,
                                                                                     vehicleLaps, wpPositions, &vehicleTrackDistances);
            }

            raceFinished = true;
            raceFinishSystem.stopCountdown();
            stopAllLocalRacers();
        };

        // =========================
        // CONTEO DE VUELTAS Y FINAL DIFERIDO (30s)
        // =========================
        if (startMoveUnlocked && !waypointsEntity.components.empty())
        {
            // Vueltas del jugador.
            if (playerEntity)
            {
                if (CMP::physic *phys = entityManager.physics_comp.Get(playerEntity); phys)
                {
                    if (!raceFinishSystem.isPlayerFinished())
                    {
                        std::vector<Vector3D> wpPositions;
                        collectWaypointPositions(wpPositions);

                        const Vector3D finishPosition = wpPositions.empty() ? phys->position : wpPositions.back();
                        hud.updateLapProgress(phys->position, checkpointPositions, finishPosition, currentLap, totalLaps);

                        if (currentLap > totalLaps)
                        {
                            if (playerFinalRaceTime < 0.0f)
                            {
                                playerFinalRaceTime = raceTime;

                                // Enviar paquete al servidor indicando que terminó la carrera (solo en multijugador)
                                if (GameConfig::mode == GameMode::Multiplayer && NetworkManager::GetInstance().HasLocalPlayerId())
                                {
                                    // Convertir raceTime a milisegundos
                                    uint64_t finishTimeMs = static_cast<uint64_t>(raceTime * 1000.0f);
                                    NetworkManager::GetInstance().SendRaceFinished(finishTimeMs, totalLaps);
                                    std::cout << "[GAME] Sent race finished packet to server - Time: " << finishTimeMs
                                              << " ms, Laps: " << totalLaps << "\n";
                                }
                            }
                            if (GameConfig::mode == GameMode::Singleplayer)
                            {
                                finalizeRaceNow();
                                return;
                            }

                            raceFinishSystem.markPlayerFinished();
                        }
                    }
                }
            }

            // Vueltas de bots locales (host/singleplayer).
            raceFinishSystem.updateBots(entityManager, isHostSimulation, totalLaps);

            // Durante la cuenta atras, se puede seguir corriendo.
            if (raceFinishSystem.isCountdownActive())
            {
                if (raceFinishSystem.tickCountdown(deltaTime))
                {
                    finalizeRaceNow();
                    return;
                }
            }

            // En multijugador, verificar si hay un countdown sincronizado del servidor
            if (GameConfig::mode == GameMode::Multiplayer)
            {
                auto &networkManager = NetworkManager::GetInstance();
                if (networkManager.HasRaceCountdown())
                {
                    auto &raceCountdown = networkManager.GetRaceCountdown();

                    // Si el servidor envía un countdown activo, sincronizar con el sistema local
                    if (raceCountdown.isActive)
                    {
                        // Si el countdown local no está activo, activarlo con el tiempo del servidor
                        if (!raceFinishSystem.isCountdownActive())
                        {
                            raceFinishSystem.reset(raceCountdown.countdownSeconds);
                            // Usar el nuevo método público startCountdown para activar el countdown
                            // sin marcar al jugador local como terminado
                            raceFinishSystem.startCountdown();
                            std::cout << "[GAME] Race countdown synchronized from server: " << raceCountdown.countdownSeconds
                                      << " seconds\n";
                        }
                        else
                        {
                            // Actualizar el tiempo restante del countdown local
                            // Nota: raceFinishSystem no tiene método para actualizar el tiempo directamente
                            // En su lugar, podemos resetearlo con el nuevo tiempo
                            raceFinishSystem.reset(raceCountdown.countdownSeconds);
                            // Reactivar el countdown usando startCountdown
                            raceFinishSystem.startCountdown();
                        }
                    }
                    else
                    {
                        // Si el servidor dice que el countdown no está activo, detenerlo localmente
                        if (raceFinishSystem.isCountdownActive())
                        {
                            raceFinishSystem.stopCountdown();
                            std::cout << "[GAME] Race countdown stopped by server\n";
                        }
                    }

                    // Limpiar el flag para no procesar el mismo paquete múltiples veces
                    networkManager.ClearRaceCountdown();
                }
            }
        }

        // ==========================
        // HOST → ENVIAR BOTS AL SERVER
        // ==========================
        if (GameConfig::mode == GameMode::Multiplayer && GameConfig::isHost)
        {
            NetBotUpdatePacket botPkt{};
            botPkt.botCount = 0;

            entityManager.entities.ForEach(
                [&](Entity &e)
                {
                    if (botPkt.botCount >= MAX_BOTS)
                        return;

                    // ✅ BOT = entidad con IA
                    if (!e.HasComponent<CMP::waypoint_follower>())
                        return;

                    CMP::physic *phys = entityManager.physics_comp.Get(&e);
                    if (!phys)
                        return;

                    NetBotState &state = botPkt.bots[botPkt.botCount++];

                    state.botId = e.id; // ← tu Entity guarda id directamente

                    state.px = phys->position.x_;
                    state.py = phys->position.y_;
                    state.pz = phys->position.z_;

                    state.vx = phys->speed.x_;
                    state.vy = phys->speed.y_;
                    state.vz = phys->speed.z_;

                    state.rotation = phys->rotation;
                });

            if (botPkt.botCount > 0)
            {
                NetworkManager::GetInstance().SendBotUpdate(botPkt);

                std::cout << "[HOST] Sending " << botPkt.botCount << " bots\n";
            }
        }

        // =========================
        // SYNC RENDER ← FÍSICA
        // =========================
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponentTriplet<CMP::RaycastHit, CMP::physic, CMP::render>())
                {
                    CMP::render *render = entityManager.render_comp.Get(&en);
                    CMP::physic *physic = entityManager.physics_comp.Get(&en);

                    render->position = physic->position;
                    render->rotation = physic->rotation;
                    render->axis_of_rotation = physic->axis_of_rotation;
                }
            });

        soundSystem.update(entityManager);
        camaraSystem.update(entityManager, deltaTime, playerEntity);
        itemSystem.update(entityManager, deltaTime, collisionSystem.engine);
        collisionSystem.update(entityManager);
        sendProjectileHitEvents();

        animationSystem.update(entityManager);

        // =========================
        // APLICAR ESTADO REMOTO
        // =========================
        if (GameConfig::mode == GameMode::Multiplayer)
        {
            netState = NetworkManager::GetInstance().GetGameState();
            applyNetworkState();
            //applyItemsUsed();
            collectAndSendProjectileStates();
            //applyProjectileStates();
            //applyProjectileHits();
        }

        raycastSystem.updateRaycast(playerEntity, entityManager);
    }

    void GameScene::render()
    {
        // Similar al ejemplo proporcionado pero corregido
        renderSystemPtr->start_draw();

        if (hudTextureWarmupIndex < hudTextureWarmupQueue.size())
        {
            const std::string &warmupPath = hudTextureWarmupQueue[hudTextureWarmupIndex++];
            renderSystemPtr->DrawTextureHUD(warmupPath.c_str(), -4096, -4096, 1, 1);
        }

        // Iniciar modo 3D con la cámara

        camaraSystem.begin_3d( *renderSystemPtr->getRender() );
        renderSystemPtr->DrawSkybox();
        // Actualizar sistemas de renderizado
        preRenderSystem.update(entityManager);
        if (sceneRoot)
        {
            if (auto *myRender = static_cast< NM::miRender* >(renderSystemPtr->getRender()))
            {
                sceneRoot->renderTree(*myRender);
            }
            else
            {
                renderSystemPtr->update(entityManager);
            }
        }
        else
        {
            renderSystemPtr->update(entityManager);
        }

        // Dibujar waypoints si está activado
        if (showWaypoints)
        {
            renderSystemPtr->debugDraw(entityManager, waypointsEntity);
        }

        // Renderizar raycast
        raycastSystem.renderRaycast(renderSystemPtr->getRender());

        // Renderizar hitboxes
        collisionSystem.renderHitboxes(entityManager, renderSystemPtr->getRender());

        // Renderizar triángulo de visión de bots
        if (showBotVision)
        {
            renderSystemPtr->debugVista(entityManager);
        }

        // Dibujar grid (como en el ejemplo)

        // Finalizar modo 3D
        camaraSystem.end_3d();

        // Dibujar texto informativo (2D sobre 3D)
        /*renderSystemPtr->DrawTextHUD("Press 1,2,3 to use items | R to reload items", 10, 10, 20, 0x505050FF);
        renderSystemPtr->DrawTextHUD("Press Y to toggle waypoint debug view", 10, 35, 20, 0x505050FF);
        renderSystemPtr->DrawTextHUD("Press R to toggle raycast + hitboxes + bot vision", 10, 60, 20, 0x505050FF);
        renderSystemPtr->DrawTextHUD("Press ESC to return to menu", 10, 85, 20, 0x505050FF);

        // Mostrar mensaje de espera para multijugador
        if (GameConfig::mode == GameMode::Multiplayer && waitingForPlayers)
        {
            int screenWidth = renderSystemPtr->getWidth();
            int screenHeight = renderSystemPtr->getHeight();

            // Fondo semitransparente
            renderSystemPtr->DrawRectangleHUD(screenWidth/2 - 200, screenHeight/2 - 50, 400, 100, 0x00000080);

            // Mensaje según si es host o cliente
            if (GameConfig::isHost)
            {
                renderSystemPtr->DrawTextHUD("HOST - Ready to start race", screenWidth/2 - 120, screenHeight/2 - 15, 25, 0x00FF00);
            }
            else
            {
                renderSystemPtr->DrawTextHUD("CLIENT - Waiting for host to start...", screenWidth/2 - 180, screenHeight/2 - 15, 20,
        0xFFFF00);
            }
        }
        renderSystemPtr->DrawTextHUD("Press ESC to return to menu", 10, 85, 20, 0x505050FF);*/

        CMP::Inventory *inventory = entityManager.inventory_comp.Get(playerEntity);

        if (playerEntity && inventory)
        {
            int yPos = 90;
            renderSystemPtr->DrawTextHUD("INVENTORY:", 10, yPos, 20, 0x00E430FF);
            yPos += 25;

            for (size_t i = 0; i < inventory->items.size(); ++i)
            {
                const auto &item = inventory->items[i];
                char itemText[128];
                snprintf(itemText, sizeof(itemText), "%zu. %s (x%d) %s", i + 1, item.name.c_str(), item.quantity,
                         item.is_active ? "[ACTIVE]" : "");

                int itemColorInt = inventory->selected_slot == static_cast<int32_t>(i) ? 0xFDF900FF : 0xFFFFFFFF;
                if (item.is_active)
                {
                    itemColorInt = 0x00E430FF;
                    // Mostrar tiempo restante para items activos
                    char timeText[64];
                    snprintf(timeText, sizeof(timeText), " - %.1fs left", item.duration - item.active_time);
                    strcat(itemText, timeText);
                }

                renderSystemPtr->DrawTextHUD(itemText, 20, yPos, 18, itemColorInt);
                yPos += 22;
            }

            char slotsText[64];
            snprintf(slotsText, sizeof(slotsText), "Slots: %zu/%d", SYS::ItemSystem::get_occupied_slots(*inventory),
                     inventory->max_capacity);
            renderSystemPtr->DrawTextHUD(slotsText, 10, yPos, 18, 0xC8C8C8FF);
            // Mostrar porcentaje de NITRO si el jugador tiene componente physics
            if (playerEntity && entityManager.physics_comp.Get(playerEntity))
            {
                CMP::physic *physic = entityManager.physics_comp.Get(playerEntity);
                yPos += 25;
                renderSystemPtr->DrawTextHUD("NITRO:", 10, yPos, 22, 0x66D7FFFF);
                yPos += 25;

                // Barra de nitro
                int nitroBarWidth = 200;
                int nitroBarHeight = 25;
                int nitroBarX = 10;
                int nitroBarY = yPos;

                // Fondo de la barra
                renderSystemPtr->DrawRectangleHUD(nitroBarX, nitroBarY, nitroBarWidth, nitroBarHeight, 0x505050FF);
                // Barra de nitro (verde cuando alto, amarillo cuando medio, rojo cuando bajo)
                int nitroFillWidth = static_cast<int>(nitroBarWidth * physic->nitroAmount);
                int nitroColorInt = 0xE62937FF;
                if (physic->nitroAmount > 0.7f)
                    nitroColorInt = 0x00E430FF;
                else if (physic->nitroAmount > 0.3f)
                    nitroColorInt = 0xFDF900FF;
                renderSystemPtr->DrawRectangleHUD(nitroBarX, nitroBarY, nitroFillWidth, nitroBarHeight, nitroColorInt);

                // Borde de la barra
                renderSystemPtr->DrawRectangleLinesHUD(nitroBarX, nitroBarY, nitroBarWidth, nitroBarHeight, 0xFFFFFFFF);

                // Texto del porcentaje
                char nitroText[32];
                snprintf(nitroText, sizeof(nitroText), "%.0f%%", physic->nitroAmount * 100.0f);
                int nitroTextX = nitroBarX + (nitroBarWidth - renderSystemPtr->MeasureTextHUD(nitroText, 18)) / 2;
                int nitroTextY = nitroBarY + (nitroBarHeight - 18) / 2;
                renderSystemPtr->DrawTextHUD(nitroText, nitroTextX, nitroTextY, 18, 0x505050FF);
                // Indicador de estado (ACTIVO / INACTIVO)
                yPos += nitroBarHeight + 5;
                if (physic->nitroActive && physic->nitroAmount > 0.f)
                {
                    renderSystemPtr->DrawTextHUD("NITRO ON", 10, yPos, 20, 0x505050FF);
                }
                else if (physic->nitroAmount <= 0.f)
                {
                    renderSystemPtr->DrawTextHUD("NITRO OUT - Drift to charge", 10, yPos, 18, 0x505050FF);
                }
                else
                {
                   
                }
            }
        }
        UI::Render();
        int position = 1;
        int totalPlayers = 1;
        int coins = 0;
        float speed = 0.f;
        CMP::physic *playerPhys = nullptr;
        if (playerEntity)
        {
            playerPhys = entityManager.physics_comp.Get(playerEntity);
            if (playerPhys)
            {
                float vx = playerPhys->speed.x_, vz = playerPhys->speed.z_;
                speed = std::sqrt(vx * vx + vz * vz); // m/s; HUD lo convierte a km/h
            }
        }
        std::string currentItem = "NONE";

        // Obtener dimensiones de la pantalla
        int screenWidth = renderSystemPtr->getWidth();
        int screenHeight = renderSystemPtr->getHeight();

        std::vector<Vector3D> minimapWaypoints;
        minimapWaypoints.reserve(waypointsEntity.components.size());
        for (auto &key : waypointsEntity.components)
        {
            const CMP::waypoint *wp = entityManager.waypoint_comp.GetByKey(&key);
            if (wp)
                minimapWaypoints.push_back(wp->position);
        }

        // Vehiculos considerados: jugador local, bots locales y entidades remotas sincronizadas.
        std::vector<Vector3D> raceVehiclePositions;
        std::vector<int> vehicleLaps;
        std::vector<float> vehicleTrackDistances;
        collectRaceStandings(minimapWaypoints, raceVehiclePositions, vehicleLaps, vehicleTrackDistances);

        totalPlayers = racePositionSystem.calculateTotalPlayers(raceVehiclePositions);
        if (playerPhys && vehicleLaps.size() == raceVehiclePositions.size())
        {
            position = racePositionSystem.calculateRacePositionWithLaps(playerPhys->position, raceVehiclePositions, vehicleLaps,
                                                                        minimapWaypoints, &vehicleTrackDistances);
        }

        if (raceFinished)
        {
            position = finalRacePosition;
            totalPlayers = finalRaceTotalPlayers;
        }

        const Vector3D *playerMiniMapPos = nullptr;
        std::vector<Vector3D> otherMiniMapCarPositions;
        otherMiniMapCarPositions.reserve(1 + remotePlayers.size() + remoteBots.size());

        if (playerEntity)
        {
            if (CMP::physic *playerPhys = entityManager.physics_comp.Get(playerEntity); playerPhys)
                playerMiniMapPos = &playerPhys->position;
        }

        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (!en.HasComponentPair<CMP::waypoint_follower, CMP::physic>())
                {
                    return;
                }

                if (CMP::physic *botPhys = entityManager.physics_comp.Get(&en); botPhys)
                {
                    otherMiniMapCarPositions.push_back(botPhys->position);
                }
            });

        for (const auto &entry : remotePlayers)
        {
            if (Entity *remote = entry.second; remote)
            {
                if (CMP::physic *remotePhys = entityManager.physics_comp.Get(remote); remotePhys)
                {
                    otherMiniMapCarPositions.push_back(remotePhys->position);
                }
            }
        }

        for (const auto &entry : remoteBots)
        {
            if (Entity *remoteBot = entry.second; remoteBot)
            {
                if (CMP::physic *remoteBotPhys = entityManager.physics_comp.Get(remoteBot); remoteBotPhys)
                {
                    otherMiniMapCarPositions.push_back(remoteBotPhys->position);
                }
            }
        }

        std::vector<HudRectangle> minimapRects;
        std::vector<HudElement> minimapTexts;
        hud.calculateMiniMap(minimapWaypoints, checkpointPositions, playerMiniMapPos, otherMiniMapCarPositions, screenWidth,
                             screenHeight, minimapRects, minimapTexts);
        for (const auto &rect : minimapRects)
        {
            if (rect.outline)
                renderSystemPtr->DrawRectangleLinesHUD(rect.posX, rect.posY, rect.width, rect.height, static_cast<int>(rect.color));
            else
                renderSystemPtr->DrawRectangleHUD(rect.posX, rect.posY, rect.width, rect.height, static_cast<int>(rect.color));
        }
        for (const auto &text : minimapTexts)
        {
            renderSystemPtr->DrawTextHUD(text.text.c_str(), text.posX, text.posY, text.fontSize, static_cast<int>(text.color));
        }

        const float displayedRaceTime = (playerFinalRaceTime >= 0.0f) ? playerFinalRaceTime : raceTime;

        auto hudElements = hud.calculateAll(position, totalPlayers, currentLap, totalLaps, displayedRaceTime, coins, speed,
                                            currentItem, screenWidth, screenHeight);

        auto backgrounds = hud.calculateBackgrounds(screenWidth);

        for (const auto &bg : backgrounds)
        {
            int x, y, width, height;
            unsigned int color;
            std::tie(x, y, width, height, color) = bg;
            renderSystemPtr->DrawRectangleHUD(x, y, width, height, static_cast<int>(color));
        }

        const std::string positionBadgePath = getPositionBadgePath(position);
        const bool usePositionBadge = !positionBadgePath.empty();

        const std::string vueltaImagePath = getVueltaImagePath(currentLap, totalLaps);
        const bool useVueltaImage = !vueltaImagePath.empty();

        for (size_t i = 0; i < hudElements.size(); ++i)
        {
            const auto &element = hudElements[i];

            // Element 0: position number; Element 1: ordinal suffix.
            if (usePositionBadge && i == 0)
            {
                int imgWidth = element.fontSize * 2;
                int imgHeight = element.fontSize;
                renderSystemPtr->DrawTextureHUD(positionBadgePath.c_str(), element.posX, element.posY, imgWidth, imgHeight);
                continue;
            }

            if (usePositionBadge && i == 1)
            {
                continue;
            }

            // Element 2: lap number - render as image if available
            if (useVueltaImage && i == 2)
            {
                int imgWidth = element.fontSize * 2;
                int imgHeight = element.fontSize;
                renderSystemPtr->DrawTextureHUD(vueltaImagePath.c_str(), element.posX, element.posY, imgWidth, imgHeight);
                continue;
            }

            renderSystemPtr->DrawTextHUD(element.text.c_str(), element.posX, element.posY, element.fontSize,
                                      static_cast<int>(element.color));
        }

        auto reverseWarningElements = hud.calculateReverseWarning(showReverseWarningHud, screenWidth);
        for (const auto &element : reverseWarningElements)
        {
            renderSystemPtr->DrawTextHUD(element.text.c_str(), element.posX, element.posY, element.fontSize,
                                      static_cast<int>(element.color));
        }

        auto raceEndCountdownElements =
            hud.calculateRaceEndCountdown(raceFinishSystem.isCountdownActive(), raceFinished,
                                          raceFinishSystem.countdownRemaining(), screenWidth);
        for (const auto &element : raceEndCountdownElements)
        {
            renderSystemPtr->DrawTextHUD(element.text.c_str(), element.posX, element.posY, element.fontSize,
                                      static_cast<int>(element.color));
        }

        if (raceFinished)
        {
            auto victoryRects = hud.calculateVictoryBackgrounds(screenWidth, screenHeight);
            for (const auto &rect : victoryRects)
            {
                if (rect.outline)
                    renderSystemPtr->DrawRectangleLinesHUD(rect.posX, rect.posY, rect.width, rect.height, static_cast<int>(rect.color));
                else
                    renderSystemPtr->DrawRectangleHUD(rect.posX, rect.posY, rect.width, rect.height, static_cast<int>(rect.color));
            }

            auto victoryTexts = hud.calculateVictoryMenu(screenWidth, screenHeight, finishMenuSelection, displayedRaceTime);
            for (const auto &element : victoryTexts)
            {
                renderSystemPtr->DrawTextHUD(element.text.c_str(), element.posX, element.posY, element.fontSize,
                                          static_cast<int>(element.color));
            }

            const int panelWidth = 520;
            const int panelHeight = 260;
            const int panelX = (screenWidth - panelWidth) / 2;
            const int panelY = (screenHeight - panelHeight) / 2;
            const std::string finalPositionText =
                "POSICION FINAL: " + std::to_string(finalRacePosition) + "/" + std::to_string(finalRaceTotalPlayers);
            const int finalPositionSize = 24;
            const int finalPositionX =
                panelX + (panelWidth - renderSystemPtr->MeasureTextHUD(finalPositionText.c_str(), finalPositionSize)) / 2;
            renderSystemPtr->DrawTextHUD(finalPositionText.c_str(), finalPositionX, panelY + 112, finalPositionSize, 0xFFFFFFFF);
        }

        // Mostrar cuenta atrás de inicio si está activa
        if (startLockSystem.shouldShowCountdown())
        {
            std::string countdownText = startLockSystem.getCountdownText();
            int screenWidth = renderSystemPtr->getWidth();
            int screenHeight = renderSystemPtr->getHeight();

            // Usar el HUD para calcular y dibujar la cuenta atrás
            auto countdownElements = hud.calculateCountdown(countdownText, screenWidth, screenHeight);

            // Dibujar el elemento de cuenta atrás (sin fondo)
            if (!countdownElements.empty())
            {
                const auto &element = countdownElements[0];
                renderSystemPtr->DrawTextHUD(element.text.c_str(), element.posX, element.posY, element.fontSize,
                                          static_cast<int>(element.color));
            }
        }

        // Dibujar FPS al final para que quede por encima del minimapa y overlays HUD.
        int fps = 0;
        if ( renderSystemPtr->getRender() )
        {
            fps = renderSystemPtr->getRender()->GetFPS();
        }
        char fpsText[32];
        snprintf(fpsText, sizeof(fpsText), "FPS: %d", fps);
        int fontSize = 20;
        int textWidth = renderSystemPtr->MeasureTextHUD(fpsText, fontSize);
        int xPos = static_cast<int>(renderSystemPtr->getWidth()) - textWidth - 10;
        renderSystemPtr->DrawTextHUD(fpsText, xPos, 10, fontSize, 0x00E430FF);

        renderSystemPtr->end_draw();
    }

    void GameScene::cleanup()
    {
        // Detener música de la partida al salir de la escena
        if (playerEntity && playerEntity->HasComponent<CMP::sound>())
        {
            entityManager.sound_comp.Get(playerEntity)->state = CMP::SoundState::Stop;
            soundSystem.update(entityManager); // Aplicar el stop inmediatamente
        }

        renderSystemPtr->UnloadSkybox();

        playerEntity = nullptr;
        staticEntity = nullptr;
        waypointsEntity = {};
        changeToScene = -1;
        transformSystem.setSceneRoot(nullptr);
        sceneRoot.reset();
        entityManager.Clear();
    }

    void GameScene::applyNetworkState()
    {
        // =======================
        // PLAYERS
        // =======================
        for (uint32_t i = 0; i < netState.playerCount; ++i)
        {
            const NetPlayerState &np = netState.players[i];

            Entity *target = nullptr;

            // 🔹 Si es el jugador local → actualizar playerEntity
            if (np.playerId == localPlayerId)
            {
                target = playerEntity;
            }
            else
            {
                // 🔹 Jugador remoto
                Entity *&remote = remotePlayers[np.playerId];

                if (!remote)
                {
                    remote = entityManager.AddEntity();

                    NM::Modelo &remoteModel = modelLib.Get("Vehicle_1")->model;

                    CMP::render render_cmp{
                        .model{&remoteModel}, .scale{1.f, 1.f, 1.f}, .color{0x0000FFFF}, .position{np.px, np.py, np.pz}};

                    CMP::physic physic_cmp{.position = {np.px, np.py, np.pz},
                                           .axis_of_rotation = {0.f, 1.f, 0.f},
                                           .speed = {0.f, 0.f, 0.f},
                                           .acceleration = {0.f, 0.f, 0.f},
                                           .force = {0.f, 0.f, 0.f},
                                           .rotation = np.rotation,
                                           .friction = 0.5f,
                                           .mass = 1.0f,
                                           .maxSpeed = 82.0f};

                    CMP::colision collision_cmp{.collisionRadiusX = 1.6f,
                                                .collisionRadiusY = 0.8f,
                                                .collisionRadiusZ = 3.0f,
                                                .colliderOffset = {0.f, 1.f, 1.7f}};

                    entityManager.render_comp.Add(remote, render_cmp);
                    entityManager.physics_comp.Add(remote, physic_cmp);
                    entityManager.collision_comp.Add(remote, collision_cmp);
                }

                target = remote;
            }

            // 🔹 Aplicar estado recibido
            if (target)
            {
                CMP::physic *phys = entityManager.physics_comp.Get(target);

                if (phys)
                {
                    if (np.playerId == localPlayerId)
                    {
                        continue; // ignorar estado del propio jugador
                    }

                    else
                    {
                        // REMOTOS → interpolación
                        float dx = np.px - phys->position.x_;
                        float dy = np.py - phys->position.y_;
                        float dz = np.pz - phys->position.z_;

                        phys->position.x_ += dx * 0.35f;
                        phys->position.y_ += dy * 0.35f;
                        phys->position.z_ += dz * 0.35f;

                        phys->speed.x_ = np.vx;
                        phys->speed.y_ = np.vy;
                        phys->speed.z_ = np.vz;

                        phys->rotation += (np.rotation - phys->rotation) * 0.35f;
                    }
                }
            }
        }

        // =======================
        // BOTS
        // =======================

        if (!GameConfig::isHost)
        {
            for (uint32_t i = 0; i < netState.botCount; ++i)
            {
                const NetBotState &nb = netState.bots[i];

                Entity *&bot = remoteBots[nb.botId];

                if (!bot)
                {
                    bot = entityManager.AddEntity();

                    NM::Modelo &model = modelLib.Get("Vehicle_1")->model;

                    CMP::render render_cmp{.model{&model}, .scale{1.f, 1.f, 1.f}, .color{0x000000FF}, .position{nb.px, nb.py, nb.pz}};

                    CMP::physic physic_cmp{.position = {nb.px, nb.py, nb.pz},
                                           .axis_of_rotation = {0.f, 1.f, 0.f},
                                           .speed = {0.f, 0.f, 0.f},
                                           .acceleration = {0.f, 0.f, 0.f},
                                           .force = {0.f, 0.f, 0.f},
                                           .rotation = nb.rotation,
                                           .friction = 1.5f,
                                           .mass = 1.0f,
                                           .maxSpeed = 120.0f};

                    CMP::colision collision_cmp{.collisionRadiusX = 1.6f,
                                                .collisionRadiusY = 0.8f,
                                                .collisionRadiusZ = 3.0f,
                                                .colliderOffset = {0.f, 1.f, 1.7f}};

                    entityManager.render_comp.Add(bot, render_cmp);
                    entityManager.physics_comp.Add(bot, physic_cmp);
                    entityManager.collision_comp.Add(bot, collision_cmp);
                }

                CMP::physic *phys = entityManager.physics_comp.Get(bot);

                if (phys)
                {
                    phys->position = {nb.px, nb.py, nb.pz};
                    phys->speed = {nb.vx, nb.vy, nb.vz};
                    phys->rotation = nb.rotation;
                }
            }
        }
    }

    void GameScene::applyItemsUsed()
    {
        // Procesar items usados por jugadores remotos
        if (GameConfig::mode != GameMode::Multiplayer)
            return;

        auto &itemsUsed = NetworkManager::GetInstance().GetItemsUsed();

        if (itemsUsed.empty())
            return;

        for (const auto &itemPkt : itemsUsed)
        {
            // No procesar nuestros propios items
            if (itemPkt.playerId == localPlayerId)
                continue;

            std::cout << "[GAME] Processing remote item use - Player: " << itemPkt.playerId << ", Item ID: " << itemPkt.itemId
                      << ", Type: " << static_cast<int>(itemPkt.itemType) << "\n";

            // Obtener el item de la librería
            CMP::Item item = DATA::ItemLibrary::get_item_by_id(itemPkt.itemId);

            // Verificar si es un item válido (si existe)
            if (item.id == 0 && itemPkt.itemId != 0)
            {
                std::cout << "[GAME] ERROR: Invalid item ID: " << itemPkt.itemId << "\n";
                continue;
            }

            // Crear el proyectil en el mundo del juego
            Vector3D itemPos{itemPkt.posX, itemPkt.posY, itemPkt.posZ};
            Vector3D itemDir{itemPkt.dirX, itemPkt.dirY, itemPkt.dirZ};

            // Normalizar dirección si no es cero
            float dirLength = std::sqrt(itemDir.x_ * itemDir.x_ + itemDir.y_ * itemDir.y_ + itemDir.z_ * itemDir.z_);
            if (dirLength > 0.0f)
            {
                itemDir.x_ /= dirLength;
                itemDir.y_ /= dirLength;
                itemDir.z_ /= dirLength;
            }

            if (item.type == CMP::ItemType::ATTACK || item.type == CMP::ItemType::ENEMY_DEBUFF)
            {
                // Buscar la entidad remota del disparador
                Entity *remoteShooter = nullptr;
                auto it = remotePlayers.find(itemPkt.playerId);
                if (it != remotePlayers.end())
                {
                    remoteShooter = it->second;
                }

                // Si no existe, crear una entidad dummy para el shooter remoto
                if (!remoteShooter)
                {
                    std::cout << "[GAME] Creating dummy entity for remote player " << itemPkt.playerId << "\n";

                    remoteShooter = entityManager.AddEntity();
                    remotePlayers[itemPkt.playerId] = remoteShooter;

                    // Agregar componentes físicos mínimos para que se pueda encontrar
                    CMP::physic physic_cmp{.position = {itemPkt.posX, itemPkt.posY, itemPkt.posZ},
                                           .axis_of_rotation = {0.f, 1.f, 0.f},
                                           .speed = {0.f, 0.f, 0.f},
                                           .acceleration = {0.f, 0.f, 0.f},
                                           .force = {0.f, 0.f, 0.f},
                                           .rotation = 0.f,
                                           .friction = 0.5f,
                                           .mass = 1.0f,
                                           .maxSpeed = 100.0f};
                    entityManager.physics_comp.Add(remoteShooter, physic_cmp);

                    CMP::colision collision_cmp{.collisionRadiusX = 1.6f,
                                                .collisionRadiusY = 0.8f,
                                                .collisionRadiusZ = 3.0f,
                                                .colliderOffset = {0.f, 1.f, 1.7f}};
                    entityManager.collision_comp.Add(remoteShooter, collision_cmp);
                }

                // Crear proyectil con el sistema correcto según el tipo de item
                Entity *projectile = nullptr;
                if (item.type == CMP::ItemType::ENEMY_DEBUFF)
                { // Orbe Rebote Debuff
                    projectile = SYS::BouncingProjectileSystem::create_bouncing_projectile(
                        entityManager, item, itemPos, itemDir,
                        remoteShooter, // Pasar entidad remota (garantizada a existir)
                        nullptr        // Usar modelo por defecto
                    );
                }
                else
                { // Otros proyectiles (con seguimiento) - ATTACK y otros
                    projectile =
                        itemSystem.projectileSystem.create_projectile(entityManager, item, itemPos, itemDir,
                                                                      remoteShooter, // Pasar entidad remota (garantizada a existir)
                                                                      nullptr        // Usar modelo por defecto
                        );
                }

                if (projectile && remoteShooter)
                {
                    CMP::Item *projectileItem = entityManager.item_comp.Get(projectile);
                    if (projectileItem)
                    {
                        projectileItem->shooter_id = remoteShooter->id;
                        projectileItem->projectile_id = localProjectileCounter++; // Asignar ID único
                        std::cout << "[GAME] Created remote projectile entity " << projectile->id << " with projectile_id "
                                  << projectileItem->projectile_id << " (type: " << static_cast<int>(item.type) << ")\n";
                    }
                }

                std::cout << "[GAME] Projectile created for remote player at position (" << itemPos.x_ << ", " << itemPos.y_ << ", "
                          << itemPos.z_ << ")\n";
            }
            else if (item.type == CMP::ItemType::SELF_BUFF)
            {
                // Los buffs personales no necesitan sincronización (se aplican localmente)
                std::cout << "[GAME] Self buff received from player (not applying to local player)\n";
            }
        }

        // Limpiar la lista de items usados
        itemsUsed.clear();
    }

    void GameScene::collectAndSendProjectileStates()
    {
        projectileSyncFrameCounter++;
        if (projectileSyncFrameCounter < PROJECTILE_SYNC_INTERVAL)
        {
            return;
        }
        projectileSyncFrameCounter = 0;

        if (GameConfig::mode != GameMode::Multiplayer || !NetworkManager::GetInstance().HasLocalPlayerId())
        {
            return;
        }

        NetProjectileStatePacket projectilePkt{};
        projectilePkt.projectileCount = 0;

        // Obtener tiempo actual para timestamp
        uint64_t currentTime = GetCurrentTimeMillis();

        // Recolectar todos los proyectiles activos
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponentPair<CMP::Item, CMP::physic>() && projectilePkt.projectileCount < MAX_PROJECTILES)
                {
                    CMP::Item *item = entityManager.item_comp.Get(&en);
                    CMP::physic *phys = entityManager.physics_comp.Get(&en);

                    if (item && phys && (item->type == CMP::ItemType::ATTACK || item->type == CMP::ItemType::ENEMY_DEBUFF))
                    {
                        // Solo enviar proyectiles que pertenezcan al jugador local
                        uint32_t localPlayerId = NetworkManager::GetInstance().GetLocalPlayerId();
                        if (item->shooter_id == localPlayerId)
                        {
                            NetProjectileState &state = projectilePkt.projectiles[projectilePkt.projectileCount++];

                            // Usar projectile_id del componente si existe, de lo contrario usar contador
                            if (item->projectile_id == 0)
                            {
                                item->projectile_id = ++localProjectileCounter;
                            }
                            state.projectileId = item->projectile_id;
                            state.shooterId = item->shooter_id;
                            state.itemId = item->id;
                            state.itemType = static_cast<uint8_t>(item->type);
                            state.px = phys->position.x_;
                            state.py = phys->position.y_;
                            state.pz = phys->position.z_;
                            state.vx = phys->speed.x_;
                            state.vy = phys->speed.y_;
                            state.vz = phys->speed.z_;
                            state.isActive = true;
                            state.serverTimestamp = currentTime;
                        }
                    }
                }
            });

        // Enviar estados de proyectiles al servidor
        if (projectilePkt.projectileCount > 0)
        {
            std::cout << "[NET] Sending " << projectilePkt.projectileCount << " projectile states\n";
            NetworkManager::GetInstance().SendProjectileState(projectilePkt);
        }
    }

    void GameScene::applyProjectileStates()
    {
        if (GameConfig::mode != GameMode::Multiplayer)
        {
            return;
        }

        auto projectileStates = NetworkManager::GetInstance().GetProjectileState();

        if (projectileStates.projectileCount > 0)
        {
            std::cout << "[NET] Received " << projectileStates.projectileCount << " projectile states\n";
        }

        // Obtener tiempo actual del cliente
        uint64_t currentTime = GetCurrentTimeMillis();

        for (uint32_t i = 0; i < projectileStates.projectileCount; ++i)
        {
            const NetProjectileState &remoteState = projectileStates.projectiles[i];

            // Crear clave única para el proyectil remoto: (shooterId << 32) | projectileId
            uint64_t projectileKey = (static_cast<uint64_t>(remoteState.shooterId) << 32) | remoteState.projectileId;

            Entity *remoteProjectile = nullptr;
            auto it = networkProjectileMap.find(projectileKey);

            if (it == networkProjectileMap.end())
            {
                // Crear nuevo proyectil remoto según el tipo de item
                std::cout << "[NET] Creating remote projectile " << remoteState.projectileId << " (item " << remoteState.itemId
                          << ") from shooter " << remoteState.shooterId << "\n";

                Vector3D pos = {remoteState.px, remoteState.py, remoteState.pz};
                Vector3D dir = {remoteState.vx, remoteState.vy, remoteState.vz};

                // Normalizar dirección si no es cero
                float dirLength = std::sqrt(dir.x_ * dir.x_ + dir.y_ * dir.y_ + dir.z_ * dir.z_);
                if (dirLength > 0.0f)
                {
                    dir.x_ /= dirLength;
                    dir.y_ /= dirLength;
                    dir.z_ /= dirLength;
                }

                // Crear item temporal para la creación del proyectil con datos completos (evita unión no inicializada)
                CMP::Item tempItem = DATA::ItemLibrary::get_item_by_id(remoteState.itemId);
                tempItem.type = static_cast<CMP::ItemType>(remoteState.itemType);
                tempItem.shooter_id = remoteState.shooterId;
                tempItem.projectile_id = remoteState.projectileId;

                // Buscar entidad del shooter remoto
                Entity *remoteShooter = nullptr;
                auto shooterIt = remotePlayers.find(remoteState.shooterId);
                if (shooterIt != remotePlayers.end())
                {
                    remoteShooter = shooterIt->second;
                }

                // Crear proyectil según el tipo (usar itemType en lugar de itemId)
                if (tempItem.type == CMP::ItemType::ENEMY_DEBUFF)
                { // Orbe Rebote Debuff
                    remoteProjectile = SYS::BouncingProjectileSystem::create_bouncing_projectile(entityManager, tempItem, pos, dir,
                                                                                                 remoteShooter, nullptr);
                }
                else
                { // Otros proyectiles (con seguimiento) - ATTACK y otros
                    remoteProjectile =
                        SYS::ProjectileSystem::create_projectile(entityManager, tempItem, pos, dir, remoteShooter, nullptr);
                }

                if (remoteProjectile)
                {
                    networkProjectileMap[projectileKey] = remoteProjectile;

                    // Inicializar estado de interpolación
                    ProjectileInterpolationState interpState;
                    interpState.lastPosition = pos;
                    interpState.lastVelocity = dir;
                    interpState.lastTimestamp = remoteState.serverTimestamp;
                    interpState.targetPosition = pos;
                    interpState.targetVelocity = dir;
                    interpState.targetTimestamp = remoteState.serverTimestamp;
                    projectileInterpolationMap[projectileKey] = interpState;
                }

                std::cout << "[GAME] Created remote projectile " << remoteState.projectileId << " from shooter "
                          << remoteState.shooterId << "\n";
            }
            else
            {
                remoteProjectile = it->second;
            }

            // Actualizar estado del proyectil remoto con interpolación
            if (remoteProjectile)
            {
                CMP::physic *phys = entityManager.physics_comp.Get(remoteProjectile);
                if (phys)
                {
                    // Obtener o crear estado de interpolación
                    auto interpIt = projectileInterpolationMap.find(projectileKey);
                    if (interpIt == projectileInterpolationMap.end())
                    {
                        ProjectileInterpolationState interpState;
                        interpState.lastPosition = {phys->position.x_, phys->position.y_, phys->position.z_};
                        interpState.lastVelocity = {phys->speed.x_, phys->speed.y_, phys->speed.z_};
                        interpState.lastTimestamp = currentTime - 100; // 100ms atrás
                        interpState.targetPosition = {remoteState.px, remoteState.py, remoteState.pz};
                        interpState.targetVelocity = {remoteState.vx, remoteState.vy, remoteState.vz};
                        interpState.targetTimestamp = remoteState.serverTimestamp;
                        projectileInterpolationMap[projectileKey] = interpState;
                    }
                    else
                    {
                        ProjectileInterpolationState &interpState = interpIt->second;

                        // Actualizar estado de interpolación
                        interpState.lastPosition = {phys->position.x_, phys->position.y_, phys->position.z_};
                        interpState.lastVelocity = {phys->speed.x_, phys->speed.y_, phys->speed.z_};
                        interpState.lastTimestamp = currentTime;
                        interpState.targetPosition = {remoteState.px, remoteState.py, remoteState.pz};
                        interpState.targetVelocity = {remoteState.vx, remoteState.vy, remoteState.vz};
                        interpState.targetTimestamp = remoteState.serverTimestamp;
                    }

                    // Calcular interpolación basada en latencia
                    float latency = static_cast<float>(currentTime - remoteState.serverTimestamp) / 1000.0f; // en segundos
                    float interpolationFactor = std::min(latency * 10.0f, 1.0f);                             // Factor de 0 a 1

                    // Interpolar posición
                    phys->position.x_ = remoteState.px + remoteState.vx * latency;
                    phys->position.y_ = remoteState.py + remoteState.vy * latency;
                    phys->position.z_ = remoteState.pz + remoteState.vz * latency;

                    // Actualizar velocidad
                    phys->speed.x_ = remoteState.vx;
                    phys->speed.y_ = remoteState.vy;
                    phys->speed.z_ = remoteState.vz;

                    std::cout << "[NET] Updated remote projectile " << remoteState.projectileId << " pos: (" << phys->position.x_
                              << ", " << phys->position.y_ << ", " << phys->position.z_ << ") latency: " << latency << "s\n";
                }
            }
        }

        // Limpiar proyectiles antiguos (más de 5 segundos sin actualizar)
        auto it = networkProjectileMap.begin();
        while (it != networkProjectileMap.end())
        {
            uint64_t projectileKey = it->first;
            Entity *projectile = it->second;

            auto interpIt = projectileInterpolationMap.find(projectileKey);
            if (interpIt != projectileInterpolationMap.end())
            {
                uint64_t timeSinceUpdate = currentTime - interpIt->second.targetTimestamp;
                if (timeSinceUpdate > 5000) // 5 segundos
                {
                    // Destruir proyectil
                    if (projectile)
                    {
                        entityManager.RemoveEntity(projectile);
                    }
                    it = networkProjectileMap.erase(it);
                    projectileInterpolationMap.erase(interpIt);
                    continue;
                }
            }
            ++it;
        }
    }

    void GameScene::applyProjectileHits()
    {
        if (GameConfig::mode != GameMode::Multiplayer)
        {
            return;
        }

        auto &projectileHits = NetworkManager::GetInstance().GetProjectileHits();

        for (const auto &hit : projectileHits)
        {
            // Solo procesar impactos que no sean del jugador local
            if (hit.shooterId == NetworkManager::GetInstance().GetLocalPlayerId())
            {
                continue; // Ya aplicamos el efecto localmente
            }

            // Encontrar la entidad objetivo
            Entity *targetEntity = nullptr;

            // Buscar en jugadores remotos
            auto it = remotePlayers.find(hit.targetId);
            if (it != remotePlayers.end())
            {
                targetEntity = it->second;
            }
            else if (hit.targetId == NetworkManager::GetInstance().GetLocalPlayerId())
            {
                // El objetivo es el jugador local
                targetEntity = playerEntity;
            }

            if (targetEntity)
            {
                // Crear item temporal para aplicar el efecto
                CMP::Item hitItem{};
                hitItem.id = hit.itemId;
                hitItem.type = static_cast<CMP::ItemType>(hit.itemType);
                hitItem.shooter_id = hit.shooterId;

                // Aplicar el efecto
                SYS::ItemEffectSystem::apply_attack_effect(entityManager, targetEntity, hitItem);

                std::cout << "[GAME] Applied remote projectile hit effect - projectile " << hit.projectileId << " hit player "
                          << hit.targetId << " with item " << hit.itemId << "\n";
            }
            else
            {
                std::cout << "[GAME] WARNING: Could not find target entity for projectile hit - targetId: " << hit.targetId << "\n";
            }
        }

        // Limpiar la lista de impactos procesados
        projectileHits.clear();
    }

    void GameScene::sendProjectileHitEvents()
    {
        if (GameConfig::mode != GameMode::Multiplayer || !NetworkManager::GetInstance().HasLocalPlayerId())
        {
            return;
        }

        // Procesar impactos registrados por el sistema de colisiones
        for (const auto &impact : SYS::ProjectileSystem::recentImpacts)
        {
            if (!impact.projectile->HasComponent<CMP::Item>())
                continue;

            CMP::Item *item = entityManager.item_comp.Get(impact.projectile);
            if (!item)
                continue;

            // Solo enviar eventos para proyectiles locales
            uint32_t localPlayerId = NetworkManager::GetInstance().GetLocalPlayerId();
            if (item->shooter_id != localPlayerId)
                continue;

            // Encontrar el ID del objetivo
            uint32_t targetId = 0;

            // Verificar si es el jugador local
            if (impact.target == playerEntity)
            {
                targetId = localPlayerId;
            }
            else
            {
                // Buscar en jugadores remotos
                for (const auto &[playerId, entity] : remotePlayers)
                {
                    if (entity == impact.target)
                    {
                        targetId = playerId;
                        break;
                    }
                }
            }

            if (targetId != 0)
            {
                // Enviar evento de impacto
                NetProjectileHitPacket hitPkt{};
                hitPkt.projectileId = item->projectile_id; // Usar projectile_id del componente
                hitPkt.shooterId = item->shooter_id;
                hitPkt.targetId = targetId;
                hitPkt.itemId = item->id;
                hitPkt.itemType = static_cast<uint8_t>(item->type);
                hitPkt.hitX = impact.hitPosition.x_;
                hitPkt.hitY = impact.hitPosition.y_;
                hitPkt.hitZ = impact.hitPosition.z_;

                NetworkManager::GetInstance().SendProjectileHit(hitPkt);

                std::cout << "[NET] Sent projectile hit - projectile " << hitPkt.projectileId << " hit player " << hitPkt.targetId
                          << "\n";
            }
        }
    }

} // namespace SCENE
