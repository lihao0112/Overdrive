#pragma once
#include <vector>
#include "../utils/PlatformUtils.hpp"
#include "shared_net/NetProtocol.h"
#include <cstring>

class Client {
public:
    bool Connect(const char* ip, int port);
    void Update(float dt);

    // SendInput eliminado - usar solo SendPlayerState para evitar conflictos

    NetStatePacket& GetGameState();
    NetLobbyUpdatePacket& GetLobbyState();
    NetRoomListPacket& GetRoomList();
    NetRoomUpdatePacket& GetRoomUpdate();
    std::vector<NetItemUsedPacket>& GetItemsUsed();
    NetProjectileStatePacket& GetProjectileState();
    NetFinalResultsPacket& GetFinalResults();
    NetRaceCountdownPacket& GetRaceCountdown();
    bool HasRaceCountdown() const { return hasRaceCountdown; }
    void ClearRaceCountdown() { hasRaceCountdown = false; }

    void SendBotUpdate(const NetBotUpdatePacket& pkt);
    void SendPlayerState(const NetPlayerUpdatePacket& pkt);
    void SendPlayerName(const char* playerName);
    void SendItemUsed(const NetItemUsedPacket& pkt);
    void SendProjectileState(const NetProjectileStatePacket& pkt);
    void SendProjectileHit(const NetProjectileHitPacket& pkt);
    std::vector<NetProjectileHitPacket>& GetProjectileHits();
    void SendPacket(const void* data, size_t size);

    uint32_t localPlayerId{0};
    bool hasPlayerId{false};
    uint32_t GetLocalPlayerId() const { return localPlayerId; }
    bool HasPlayerId() const { return hasPlayerId; }

private:
    Platform::SocketHandle socketFd{Platform::INVALID_SOCKET_HANDLE};
    sockaddr_in serverAddr{};

    NetStatePacket gameState;
    NetLobbyUpdatePacket lobbyState;
    NetRoomListPacket roomList;
    NetRoomUpdatePacket roomUpdate;
    std::vector<NetItemUsedPacket> itemsUsed;
    NetProjectileStatePacket projectileState;
    std::vector<NetProjectileHitPacket> projectileHits;
    NetFinalResultsPacket finalResults;
    
    // Race countdown state
    NetRaceCountdownPacket raceCountdown;
    bool hasRaceCountdown{false};
};
