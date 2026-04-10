#pragma once
#include <memory>
#include "Client.h"
#include "shared_net/NetProtocol.h"
#include <iostream>
#include <vector>

class NetworkManager {
public:
    // Singleton pattern
    static NetworkManager& GetInstance() {
        static NetworkManager instance;
        return instance;
    }
    
    // Eliminar constructores de copia y asignación
    NetworkManager(const NetworkManager&) = delete;
    NetworkManager& operator=(const NetworkManager&) = delete;
    
    bool Connect(const char* ip, int port, uint32_t persistentId = 0, const char* playerName = nullptr);
    void Update(float dt);

    // SendPlayerInput eliminado - usar solo SendPlayerState para evitar conflictos
    NetStatePacket& GetGameState();
    NetLobbyUpdatePacket& GetLobbyState();
    NetRoomListPacket& GetRoomList();
    NetRoomUpdatePacket& GetRoomUpdate();
    std::vector<NetItemUsedPacket>& GetItemsUsed();
    NetProjectileStatePacket& GetProjectileState();
    std::vector<NetProjectileHitPacket>& GetProjectileHits();
    NetFinalResultsPacket& GetFinalResults();
    NetRaceCountdownPacket& GetRaceCountdown();
    bool HasRaceCountdown() const;
    void ClearRaceCountdown();

    void SendBotUpdate(const NetBotUpdatePacket& pkt);
    void SendPlayerState(const NetPlayerUpdatePacket& pkt);
    void SendPlayerName(const char* playerName);
    void SendItemUsed(const NetItemUsedPacket& pkt);
    void SendProjectileState(const NetProjectileStatePacket& pkt);
    void SendProjectileHit(const NetProjectileHitPacket& pkt);
    void SendRaceFinished(uint64_t finishTime, uint32_t totalLaps);
    
    // Funciones de manejo de salas
    void CreateRoom(const char* roomName, uint32_t maxPlayers = 4, bool isPrivate = false, const char* password = "");
    void JoinRoom(uint32_t roomId, const char* password = "");
    void LeaveRoom();
    void KickPlayer(uint32_t targetPlayerId);
    void StartGame();
    void SetPlayerReady(bool isReady);
    void StartRace(); // Enviar comando para iniciar carrera (solo host)
    
    uint32_t GetLocalPlayerId() const;
    uint32_t GetPersistentId() const { return persistentId; }
    bool HasLocalPlayerId() const;
    bool HasLocalPlayer() const;
    
    bool IsRaceStarted() const;
    
    // Estado de salas
    bool IsInRoom() const { return currentRoomId != 0; }
    uint32_t GetCurrentRoomId() const { return currentRoomId; }
    bool IsRoomHost() const { return isRoomHost; }
    bool IsPlayerReady() const { return isPlayerReady; }
    const std::vector<NetRoomInfo>& GetAvailableRooms() const { return availableRooms; }

private:
    NetworkManager() = default;
    
    std::unique_ptr<Client> client;
    
    // Estado de salas
    uint32_t currentRoomId{0};
    bool isRoomHost{false};
    bool isPlayerReady{false};
    NetRoomListPacket roomList;
    NetRoomUpdatePacket roomUpdate;
    std::vector<NetRoomInfo> availableRooms;
    
    // ID persistente del jugador (desde Preferences)
    uint32_t persistentId{0};
};
