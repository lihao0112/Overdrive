#pragma once
#include "shared_net/NetProtocol.h"
#include "shared_physics/CarPhysics.h"
#include <unordered_map>
#include <netinet/in.h>
#include <cstdint>
#include <vector>
#include <ctime>
#include <string>
#include <functional>
#include <cstring>

struct ClientKey
{
    uint32_t ip;
    uint16_t port;

    bool operator==(const ClientKey& other) const
    {
        return ip == other.ip && port == other.port;
    }
};

struct ClientKeyHash
{
    std::size_t operator()(const ClientKey& k) const
    {
        return std::hash<uint32_t>()(k.ip)
             ^ (std::hash<uint16_t>()(k.port) << 1);
    }
};

struct ClientInfo
{
    sockaddr_in addr;
    NetPlayerState state;
    double lastPacketTime{0.0};  // Para timeout de clientes
    char playerName[32];         // Nombre del jugador en lobby
    uint32_t roomId{0};          // ID de la sala a la que pertenece (0 = sin sala)
    bool isReady{false};         // ¿Está listo para jugar?
    uint32_t persistentId{0};    // ID persistente del jugador (desde Preferences)
    
    // Estado de carrera simplificado
    bool hasFinished{false};     // ¿Ha terminado la carrera?
    uint64_t finishTime{0};      // Tiempo de finalización (ms)
    uint32_t finishPosition{0};  // Posición de llegada (0 = no ha terminado)
};

struct ServerBot
{
    uint32_t botId;
    CarPhysicsState physics;
};

struct RoomInfo
{
    uint32_t roomId;
    char roomName[MAX_ROOM_NAME_LENGTH];
    uint32_t maxPlayers;
    bool isPrivate;
    char password[32];
    bool isInGame{false};
    uint32_t hostPlayerId{0};  // ID del jugador host
    uint32_t mapSeed{0};       // Seed para generación determinista del mapa
    uint32_t mapId{0};         // ID del mapa seleccionado (0-8)
    
    // Configuración de carrera
    uint32_t totalLaps{3};     // Vueltas totales (configurable)
    uint32_t totalCheckpoints{4}; // Checkpoints por vuelta (configurable)
    
    // Lista de jugadores en la sala
    std::vector<uint32_t> playerIds;
    
    // Constructor
    RoomInfo(uint32_t id, const char* name, uint32_t max, bool priv, const char* pass = "")
        : roomId(id), maxPlayers(max), isPrivate(priv), isInGame(false), hostPlayerId(0)
    {
        strncpy(roomName, name, sizeof(roomName) - 1);
        roomName[sizeof(roomName) - 1] = '\0';
        
        if (priv && pass)
        {
            strncpy(password, pass, sizeof(password) - 1);
            password[sizeof(password) - 1] = '\0';
        }
        else
        {
            password[0] = '\0';
        }
    }
    
    // Verificar si la sala está llena
    bool isFull() const { return playerIds.size() >= maxPlayers; }
    
    // Verificar si un jugador está en la sala
    bool hasPlayer(uint32_t playerId) const
    {
        for (auto id : playerIds)
        {
            if (id == playerId) return true;
        }
        return false;
    }
    
    // Agregar jugador a la sala
    bool addPlayer(uint32_t playerId)
    {
        if (isFull() || hasPlayer(playerId)) return false;
        playerIds.push_back(playerId);
        
        // Si es el primer jugador, es el host
        if (playerIds.size() == 1)
        {
            hostPlayerId = playerId;
        }
        
        return true;
    }
    
    // Remover jugador de la sala
    bool removePlayer(uint32_t playerId)
    {
        for (auto it = playerIds.begin(); it != playerIds.end(); ++it)
        {
            if (*it == playerId)
            {
                playerIds.erase(it);
                
                // Si el host se va, asignar nuevo host
                if (playerId == hostPlayerId && !playerIds.empty())
                {
                    hostPlayerId = playerIds[0];
                }
                else if (playerIds.empty())
                {
                    hostPlayerId = 0;
                }
                
                return true;
            }
        }
        return false;
    }
    
    // Verificar si todos los jugadores están listos
    bool allPlayersReady(const std::unordered_map<ClientKey, ClientInfo, ClientKeyHash>& clients) const
    {
        if (playerIds.empty()) return false;
        
        for (auto playerId : playerIds)
        {
            // Buscar el cliente
            bool found = false;
            for (const auto& [key, client] : clients)
            {
                if (client.state.playerId == playerId)
                {
                    if (!client.isReady) return false;
                    found = true;
                    break;
                }
            }
            if (!found) return false;
        }
        return true;
    }
};

class Server
{
public:
    bool Start(uint16_t port);
    void Run();

private:
    int socketFd{-1};
    std::unordered_map<ClientKey, ClientInfo, ClientKeyHash> clients;
    uint32_t nextPlayerId{1};
    uint32_t nextRoomId{1};
    std::unordered_map<uint32_t, NetBotState> botStates;
    
    // Sistema de salas
    std::unordered_map<uint32_t, RoomInfo> rooms;
    
    // Lobby state
    float lobbyCountdown{30.0f};  // 30 segundos para que se unan todos
    bool raceStarted{false};      // ¿Ha empezado la carrera?
    double lastLobbyUpdate{0.0};  // Última actualización del lobby
    double lastRoomListUpdate{0.0}; // Última actualización de lista de salas
    
    // Race timeout state
    bool raceTimeoutActive{false};    // ¿Está activo el timeout de carrera?
    double raceTimeoutStart{0.0};     // Cuándo empezó el timeout
    double raceTimeoutDuration{30.0}; // Duración del timeout (30 segundos)

    void processInput();
    void broadcastState();
    void broadcastLobbyState();
    void broadcastRoomList();
    void broadcastRoomUpdate(uint32_t roomId);
    void broadcastItemUsed(const NetItemUsedPacket& pkt, const ClientKey& senderKey);
    void broadcastProjectileState(const NetProjectileStatePacket& pkt, const ClientKey& senderKey);
    void broadcastProjectileHit(const NetProjectileHitPacket& pkt, const ClientKey& senderKey);
    void broadcastFinalResults(uint32_t roomId);
    void broadcastRaceCountdown(uint32_t roomId, float countdownSeconds, bool isActive);
    void removeInactiveClients();
    
    // Funciones de manejo de carrera simplificadas
    void handleRaceFinished(const NetRaceFinishedPacket& pkt, const ClientKey& senderKey);
    void calculateFinalResults(uint32_t roomId, NetFinalResultsPacket& results);
    void forceRaceEndForAllRooms();
    
    // Funciones de manejo de salas
    uint32_t createRoom(const char* name, uint32_t maxPlayers, bool isPrivate, const char* password);
    bool joinRoom(uint32_t roomId, uint32_t playerId, const char* password = "");
    bool leaveRoom(uint32_t playerId);
    bool kickPlayer(uint32_t hostPlayerId, uint32_t targetPlayerId);
    bool startGame(uint32_t roomId, uint32_t requestedLapCount, uint32_t requestedMapSeed, uint32_t requestedMapId);
    
    // Utilidades
    ClientKey findClientKeyByPlayerId(uint32_t playerId) const;
    ClientInfo* findClientByPlayerId(uint32_t playerId);
    RoomInfo* findRoomByPlayerId(uint32_t playerId);
    
    double getCurrentTime() const;
    
    static constexpr double CLIENT_TIMEOUT = 30.0;  // Segundos sin paquetes antes de eliminar (aumentado de 5 a 30)
    static constexpr double LOBBY_UPDATE_INTERVAL = 0.1; // Actualizar lobby cada 100ms
    static constexpr double ROOM_LIST_UPDATE_INTERVAL = 1.0; // Actualizar lista de salas cada segundo
};
