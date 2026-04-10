#include "NetworkManager.h"
#include "shared_net/NetProtocol.h"
#include "../GameConfig.hpp"

bool NetworkManager::Connect(const char* ip, int port, uint32_t persistentId, const char* playerName) {
    // Guardar persistentId
    this->persistentId = persistentId;
    
    // Si ya estamos conectados, no crear un nuevo cliente
    if (client && client->HasPlayerId()) {
        std::cout << "[NETWORK] Already connected with playerId=" << client->GetLocalPlayerId() 
                  << ", persistentId=" << persistentId << ". Skipping reconnect.\n";
        return true;
    }
    
    // Si hay un cliente existente pero sin ID (conexión pendiente), cerrarlo primero
    if (client) {
        std::cout << "[NETWORK] Closing existing connection before reconnecting.\n";
        // Nota: En una implementación real, necesitaríamos un método Disconnect() en Client
        client.reset();
    }
    
    client = std::make_unique<Client>();
    bool connected = client->Connect(ip, port);
    
    // Si tenemos persistentId y playerName, enviar paquete especial
    if (connected && persistentId != 0 && playerName != nullptr) {
        // Crear buffer con header + payload
        alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetPlayerHelloPacket)];
        
        // Header
        NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
        header->magic = NET_MAGIC;
        header->version = NET_VERSION;
        header->type = PKT_PLAYER_HELLO;
        header->length = sizeof(NetPlayerHelloPacket);
        header->sessionToken = 0;
        
        // Payload
        NetPlayerHelloPacket* pkt = reinterpret_cast<NetPlayerHelloPacket*>(buffer + sizeof(NetHeader));
        pkt->persistentId = persistentId;
        strncpy(pkt->playerName, playerName, sizeof(pkt->playerName) - 1);
        pkt->playerName[sizeof(pkt->playerName) - 1] = '\0';
        
        // Enviar paquete al servidor
        client->SendPacket(buffer, sizeof(buffer));
        
        std::cout << "[NETWORK] Sent PlayerHello with persistentId=" << persistentId 
                  << ", name='" << playerName << "'\n";
    }
    
    return connected;
}

void NetworkManager::Update(float dt) {
    if (client)
    {
        client->Update(dt);
        
        // Actualizar la lista de salas desde el cliente
        roomList = client->GetRoomList();
        roomUpdate = client->GetRoomUpdate();
        
        // Actualizar el vector de salas disponibles
        availableRooms.clear();
        for (uint32_t i = 0; i < roomList.roomCount; i++)
        {
            availableRooms.push_back(roomList.rooms[i]);
        }
        
        // Actualizar estado de sala actual si estamos en una sala
        if (roomUpdate.roomInfo.roomId != 0)
        {
            // Actualizar currentRoomId
            currentRoomId = roomUpdate.roomInfo.roomId;
            
            // Verificar si somos el host de esta sala
            uint32_t localPlayerId = GetLocalPlayerId();
            isRoomHost = false;
            
            for (uint32_t i = 0; i < roomUpdate.roomInfo.playerCount; i++)
            {
                const auto& player = roomUpdate.roomInfo.players[i];
                if (player.playerId == localPlayerId && player.isHost)
                {
                    isRoomHost = true;
                    break;
                }
            }
            
            // Loggear estado de sala para depuración
            static bool loggedRoomState = false;
            if (!loggedRoomState)
            {
                std::cout << "[NETWORK] Room update received: ID=" << currentRoomId 
                          << ", Name='" << roomUpdate.roomInfo.roomName 
                          << "', Players=" << roomUpdate.roomInfo.playerCount 
                          << "/" << roomUpdate.roomInfo.maxPlayers 
                          << ", isHost=" << (isRoomHost ? "Yes" : "No")
                          << ", isInGame=" << (roomUpdate.roomInfo.isInGame ? "Yes" : "No") << "\n";
                loggedRoomState = true;
            }
            
            // Si el juego ha comenzado, loggear y guardar seed del mapa
            if (roomUpdate.roomInfo.isInGame)
            {
                std::cout << "[NETWORK] Game has started in room " << currentRoomId << "!\n";
                
                // Guardar seed del mapa desde roomInfo
                GameConfig::mapSeed = roomUpdate.roomInfo.mapSeed;
                
                // Guardar mapId desde roomInfo
                GameConfig::mapId = roomUpdate.roomInfo.mapId;
                
                // Guardar configuración de vueltas enviada por el servidor
                uint32_t lapCount = roomUpdate.roomInfo.raceLapCount;
                if (lapCount < 1) lapCount = 1;
                else if (lapCount > 5) lapCount = 5;
                GameConfig::raceLapCount = static_cast<int>(lapCount);
                
                std::cout << "[NETWORK] Map seed received from server: " << GameConfig::mapSeed << "\n";
                std::cout << "[NETWORK] Map ID received from server: " << GameConfig::mapId << "\n";
                std::cout << "[NETWORK] Lap count received from server: " << GameConfig::raceLapCount << "\n";
            }
        }
        else if (currentRoomId != 0)
        {
            // Ya no estamos en una sala
            currentRoomId = 0;
            isRoomHost = false;
            isPlayerReady = false;
            std::cout << "[NETWORK] Left room, resetting state\n";
        }
    }
}

// SendPlayerInput eliminado - usar SendPlayerState en su lugar

NetStatePacket& NetworkManager::GetGameState(){
    return client->GetGameState();
}

void NetworkManager::SendBotUpdate(const NetBotUpdatePacket& pkt)
{
    if (client)
        client->SendBotUpdate(pkt);
}

void NetworkManager::SendPlayerState(const NetPlayerUpdatePacket& pkt)
{
    if (client)
        client->SendPlayerState(pkt);
}

void NetworkManager::SendPlayerName(const char* playerName)
{
    if (client)
        client->SendPlayerName(playerName);
}

void NetworkManager::SendItemUsed(const NetItemUsedPacket& pkt)
{
    if (client)
        client->SendItemUsed(pkt);
}

void NetworkManager::SendProjectileState(const NetProjectileStatePacket& pkt)
{
    if (client)
        client->SendProjectileState(pkt);
}

uint32_t NetworkManager::GetLocalPlayerId() const
{
    return client->GetLocalPlayerId();
}

bool NetworkManager::HasLocalPlayerId() const
{
    return client && client->HasPlayerId();
}

bool NetworkManager::HasLocalPlayer() const
{
    return client && client->HasPlayerId();
}

NetLobbyUpdatePacket& NetworkManager::GetLobbyState()
{
    static NetLobbyUpdatePacket emptyLobby{};
    if (client)
        return client->GetLobbyState();
    return emptyLobby;
}

NetRoomListPacket& NetworkManager::GetRoomList()
{
    return roomList;
}

NetRoomUpdatePacket& NetworkManager::GetRoomUpdate()
{
    return roomUpdate;
}

std::vector<NetItemUsedPacket>& NetworkManager::GetItemsUsed()
{
    static std::vector<NetItemUsedPacket> emptyItems;
    if (client)
        return client->GetItemsUsed();
    return emptyItems;
}

NetProjectileStatePacket& NetworkManager::GetProjectileState()
{
    static NetProjectileStatePacket emptyProjectiles{};
    if (client)
        return client->GetProjectileState();
    return emptyProjectiles;
}

std::vector<NetProjectileHitPacket>& NetworkManager::GetProjectileHits()
{
    static std::vector<NetProjectileHitPacket> emptyHits;
    if (client)
        return client->GetProjectileHits();
    return emptyHits;
}

NetFinalResultsPacket& NetworkManager::GetFinalResults()
{
    static NetFinalResultsPacket emptyResults{};
    if (client)
        return client->GetFinalResults();
    return emptyResults;
}

void NetworkManager::SendProjectileHit(const NetProjectileHitPacket& pkt)
{
    if (client)
        client->SendProjectileHit(pkt);
}

bool NetworkManager::IsRaceStarted() const
{
    if (client)
        return client->GetLobbyState().raceStarted;
    return false;
}

// =======================
// Funciones de manejo de salas
// =======================
void NetworkManager::CreateRoom(const char* roomName, uint32_t maxPlayers, bool isPrivate, const char* password)
{
    if (!client) return;
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetCreateRoomPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_CREATE_ROOM;
    header->length = sizeof(NetCreateRoomPacket);
    header->sessionToken = 0;
    
    // Payload
    NetCreateRoomPacket* pkt = reinterpret_cast<NetCreateRoomPacket*>(buffer + sizeof(NetHeader));
    strncpy(pkt->roomName, roomName, sizeof(pkt->roomName) - 1);
    pkt->roomName[sizeof(pkt->roomName) - 1] = '\0';
    pkt->maxPlayers = maxPlayers;
    pkt->isPrivate = isPrivate;
    
    if (isPrivate && password)
    {
        strncpy(pkt->password, password, sizeof(pkt->password) - 1);
        pkt->password[sizeof(pkt->password) - 1] = '\0';
    }
    else
    {
        pkt->password[0] = '\0';
    }
    
    // Enviar paquete al servidor
    client->SendPacket(buffer, sizeof(buffer));
    
    std::cout << "[CLIENT] Creating room: " << roomName 
              << ", MaxPlayers: " << maxPlayers 
              << ", Private: " << (isPrivate ? "Yes" : "No") << "\n";
}

void NetworkManager::JoinRoom(uint32_t roomId, const char* password)
{
    if (!client) return;
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetJoinRoomPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_JOIN_ROOM;
    header->length = sizeof(NetJoinRoomPacket);
    header->sessionToken = 0;
    
    // Payload
    NetJoinRoomPacket* pkt = reinterpret_cast<NetJoinRoomPacket*>(buffer + sizeof(NetHeader));
    pkt->roomId = roomId;
    
    if (password)
    {
        strncpy(pkt->password, password, sizeof(pkt->password) - 1);
        pkt->password[sizeof(pkt->password) - 1] = '\0';
    }
    else
    {
        pkt->password[0] = '\0';
    }
    
    // Enviar paquete al servidor
    client->SendPacket(buffer, sizeof(buffer));
    
    std::cout << "[CLIENT] Joining room: " << roomId << "\n";
}

void NetworkManager::LeaveRoom()
{
    if (!client || currentRoomId == 0) return;
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetLeaveRoomPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_LEAVE_ROOM;
    header->length = sizeof(NetLeaveRoomPacket);
    header->sessionToken = 0;
    
    // Payload
    NetLeaveRoomPacket* pkt = reinterpret_cast<NetLeaveRoomPacket*>(buffer + sizeof(NetHeader));
    pkt->playerId = GetLocalPlayerId();
    
    // Enviar paquete al servidor
    client->SendPacket(buffer, sizeof(buffer));
    
    std::cout << "[CLIENT] Leaving room: " << currentRoomId << "\n";
    
    // Resetear estado local
    currentRoomId = 0;
    isRoomHost = false;
    isPlayerReady = false;
}

void NetworkManager::KickPlayer(uint32_t targetPlayerId)
{
    if (!client || !isRoomHost) return;
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetKickPlayerPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_KICK_PLAYER;
    header->length = sizeof(NetKickPlayerPacket);
    header->sessionToken = 0;
    
    // Payload
    NetKickPlayerPacket* pkt = reinterpret_cast<NetKickPlayerPacket*>(buffer + sizeof(NetHeader));
    pkt->targetPlayerId = targetPlayerId;
    
    // Enviar paquete al servidor
    client->SendPacket(buffer, sizeof(buffer));
    
    std::cout << "[CLIENT] Kicking player: " << targetPlayerId << "\n";
}

void NetworkManager::StartGame()
{
    std::cout << "[NETWORK] StartGame() called - Checking conditions...\n";
    std::cout << "[NETWORK]   client exists: " << (client ? "Yes" : "No") << "\n";
    std::cout << "[NETWORK]   isRoomHost: " << (isRoomHost ? "Yes" : "No") << "\n";
    std::cout << "[NETWORK]   currentRoomId: " << currentRoomId << "\n";
    
    if (!client || !isRoomHost) 
    {
        std::cout << "[NETWORK] StartGame() ABORTED - Missing client or not host\n";
        return;
    }
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetStartGamePacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_START_GAME;
    header->length = sizeof(NetStartGamePacket);
    header->sessionToken = 0;
    
    // Payload
    NetStartGamePacket* pkt = reinterpret_cast<NetStartGamePacket*>(buffer + sizeof(NetHeader));
    pkt->roomId = currentRoomId;
    int lapCount = GameConfig::raceLapCount;
    if (lapCount < 1) lapCount = 1;
    else if (lapCount > 5) lapCount = 5;
    pkt->raceLapCount = static_cast<uint32_t>(lapCount);
    pkt->mapSeed = GameConfig::mapSeed;
    pkt->mapId = GameConfig::mapId;
    
    // Enviar paquete al servidor
    client->SendPacket(buffer, sizeof(buffer));
    
    std::cout << "[NETWORK] StartGame() SUCCESS - PKT_START_GAME sent to server for room: " << currentRoomId 
              << ", mapSeed=" << pkt->mapSeed << ", mapId=" << pkt->mapId << ", laps=" << pkt->raceLapCount << "\n";
}

void NetworkManager::SetPlayerReady(bool isReady)
{
    if (!client || currentRoomId == 0) return;
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetPlayerReadyPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_PLAYER_READY;
    header->length = sizeof(NetPlayerReadyPacket);
    header->sessionToken = 0;
    
    // Payload
    NetPlayerReadyPacket* pkt = reinterpret_cast<NetPlayerReadyPacket*>(buffer + sizeof(NetHeader));
    pkt->playerId = GetLocalPlayerId();
    pkt->isReady = isReady;
    
    // Enviar paquete al servidor
    client->SendPacket(buffer, sizeof(buffer));
    
    isPlayerReady = isReady;
    
    std::cout << "[CLIENT] Player ready state: " << (isReady ? "Ready" : "Not Ready") << "\n";
}

void NetworkManager::StartRace()
{
    std::cout << "[NETWORK] StartRace() called - Sending race start command\n";
    std::cout << "[NETWORK]   client exists: " << (client ? "Yes" : "No") << "\n";
    std::cout << "[NETWORK]   isRoomHost: " << (isRoomHost ? "Yes" : "No") << "\n";
    
    if (!client || !isRoomHost) 
    {
        std::cout << "[NETWORK] StartRace() ABORTED - Missing client or not host\n";
        return;
    }
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetStartRacePacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_START_RACE;
    header->length = sizeof(NetStartRacePacket);
    header->sessionToken = 0;
    
    // Payload
    NetStartRacePacket* pkt = reinterpret_cast<NetStartRacePacket*>(buffer + sizeof(NetHeader));
    pkt->start = true;
    
    // Enviar paquete al servidor
    client->SendPacket(buffer, sizeof(buffer));
    
    std::cout << "[NETWORK] StartRace() SUCCESS - PKT_START_RACE sent to server\n";
}

void NetworkManager::SendRaceFinished(uint64_t finishTime, uint32_t totalLaps)
{
    if (!client || !HasLocalPlayerId()) 
    {
        std::cout << "[NETWORK] SendRaceFinished() ABORTED - Missing client or playerId\n";
        return;
    }
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetRaceFinishedPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_RACE_FINISHED;
    header->length = sizeof(NetRaceFinishedPacket);
    header->sessionToken = 0;
    
    // Payload
    NetRaceFinishedPacket* pkt = reinterpret_cast<NetRaceFinishedPacket*>(buffer + sizeof(NetHeader));
    pkt->playerId = GetLocalPlayerId();
    pkt->finishTime = finishTime;
    pkt->totalLaps = totalLaps;
    
    // Enviar paquete al servidor
    client->SendPacket(buffer, sizeof(buffer));
    
    std::cout << "[NETWORK] SendRaceFinished() SUCCESS - Player " << pkt->playerId 
              << " finished race in " << finishTime << " ms with " << totalLaps << " laps\n";
}

NetRaceCountdownPacket& NetworkManager::GetRaceCountdown()
{
    static NetRaceCountdownPacket emptyCountdown{};
    if (client)
        return client->GetRaceCountdown();
    return emptyCountdown;
}

bool NetworkManager::HasRaceCountdown() const
{
    return client && client->HasRaceCountdown();
}

void NetworkManager::ClearRaceCountdown()
{
    if (client)
        client->ClearRaceCountdown();
}
