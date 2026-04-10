#include "Client.h"
#include "../utils/PlatformUtils.hpp"
#include <cstring>
#include <iostream>

// Macro para debug (comentar en producción)
#define NET_DEBUG 0

#if NET_DEBUG
    #define NET_LOG(msg) std::cout << msg << std::endl
#else
    #define NET_LOG(msg)
#endif

bool Client::Connect(const char* ip, int port)
{
    socketFd = socket(AF_INET, SOCK_DGRAM, 0);
    if (socketFd == Platform::INVALID_SOCKET_HANDLE)
        return false;
    
    // Hacer el socket no bloqueante
    Platform::SetNonBlocking(socketFd);

    // BIND LOCAL (PUERTO AUTOMÁTICO)
    sockaddr_in localAddr{};
    localAddr.sin_family = AF_INET;
    localAddr.sin_addr.s_addr = INADDR_ANY;
    localAddr.sin_port = 0; // el SO elige el puerto

    if (bind(socketFd, (sockaddr*)&localAddr, sizeof(localAddr)) < 0)
    {
        perror("Client bind failed");
        return false;
    }

    // Obtener y loggear el puerto local asignado
    sockaddr_in actualAddr{};
    socklen_t addrLen = sizeof(actualAddr);
    if (getsockname(socketFd, (sockaddr*)&actualAddr, &addrLen) == 0)
    {
        uint16_t localPort = ntohs(actualAddr.sin_port);
        std::cout << "[CLIENT] Bound to local port: " << localPort << "\n";
    }

    // === SERVIDOR ===
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    inet_pton(AF_INET, ip, &serverAddr.sin_addr);

    // Enviar paquete inicial para registrarse en el servidor
    // No enviar playerId aquí, el servidor lo asignará
    // Crear buffer con header + paquete
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetPlayerUpdatePacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_HELLO;  // Usar tipo HELLO para conexión inicial
    header->length = sizeof(NetPlayerUpdatePacket);
    header->sessionToken = 0;  // Token 0 para handshake inicial
    
    // Payload
    NetPlayerUpdatePacket* hello = reinterpret_cast<NetPlayerUpdatePacket*>(buffer + sizeof(NetHeader));
    hello->playerId = 0; // El servidor asignará el ID
    hello->px = 0.0f;
    hello->py = 0.0f;
    hello->pz = 0.0f;
    hello->vx = 0.0f;
    hello->vy = 0.0f;
    hello->vz = 0.0f;
    hello->rotation = 0.0f;

    sendto(
        socketFd,
        buffer,
        sizeof(buffer),
        0,
        (sockaddr*)&serverAddr,
        sizeof(serverAddr)
    );

    std::cout << "[CLIENT] Connected to " << ip << ":" << port << "\n";
    return true;
}


void Client::Update(float)
{
    // Buffer suficientemente grande para cualquier paquete
    // Calcular tamaños para debug
    constexpr size_t SIZE_LOBBY = sizeof(NetLobbyUpdatePacket);
    constexpr size_t SIZE_ROOM_LIST = sizeof(NetRoomListPacket);
    constexpr size_t SIZE_STATE = sizeof(NetStatePacket);
    constexpr size_t SIZE_ROOM_UPDATE = sizeof(NetRoomUpdatePacket);
    constexpr size_t SIZE_WELCOME = sizeof(NetWelcomePacket);
    
    // Loggear tamaños para debug
    static bool firstTime = true;
    if (firstTime)
    {
        std::cout << "[CLIENT] DEBUG: Packet sizes - Lobby: " << SIZE_LOBBY 
                  << ", RoomList: " << SIZE_ROOM_LIST 
                  << ", State: " << SIZE_STATE 
                  << ", RoomUpdate: " << SIZE_ROOM_UPDATE 
                  << ", Welcome: " << SIZE_WELCOME << "\n";
        firstTime = false;
    }
    
    // Usar el tamaño más grande + header
    constexpr size_t MAX_PACKET_SIZE = 
        SIZE_LOBBY > SIZE_ROOM_LIST ? SIZE_LOBBY : SIZE_ROOM_LIST;
    constexpr size_t MAX_PACKET_SIZE2 = 
        MAX_PACKET_SIZE > SIZE_STATE ? MAX_PACKET_SIZE : SIZE_STATE;
    constexpr size_t MAX_PACKET_SIZE3 = 
        MAX_PACKET_SIZE2 > SIZE_ROOM_UPDATE ? MAX_PACKET_SIZE2 : SIZE_ROOM_UPDATE;
    constexpr size_t MAX_PACKET_SIZE4 = 
        MAX_PACKET_SIZE3 > SIZE_WELCOME ? MAX_PACKET_SIZE3 : SIZE_WELCOME;
    
    constexpr size_t BUFFER_SIZE = sizeof(NetHeader) + MAX_PACKET_SIZE4;
    
    alignas(64) char buffer[BUFFER_SIZE];

    sockaddr_in from{};
    socklen_t fromLen = sizeof(from);

    int received = 0;

    // Drenar todos los paquetes pendientes
    while (true)
    {
        received = recvfrom(
            socketFd,
            reinterpret_cast<char*>(buffer),
            sizeof(buffer),
            0,  // No flags, socket ya es no bloqueante
            (sockaddr*)&from,
            &fromLen
        );

        if (received <= 0)
            break;

        // Loggear recepción de paquete
        std::cout << "[CLIENT] Received packet: " << received << " bytes from " 
                  << inet_ntoa(from.sin_addr) << ":" << ntohs(from.sin_port) << "\n";

        // Verificar que el paquete tenga al menos el tamaño del header
        if (received < static_cast<int>(sizeof(NetHeader)))
        {
            std::cout << "[CLIENT] Packet too small for header: " << received << " bytes\n";
            continue;
        }

        // Verificar magic number
        NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
        if (header->magic != NET_MAGIC)
        {
            std::cout << "[CLIENT] Invalid magic number: " << header->magic << " (expected " << NET_MAGIC << ")\n";
            continue;
        }

        // Verificar versión
        if (header->version != NET_VERSION)
        {
            std::cout << "[CLIENT] Unsupported protocol version: " << header->version << "\n";
            continue;
        }

        // Loggear tipo de paquete con más detalle
        std::cout << "[CLIENT] Processing packet - Type: " << header->type 
                  << " (PKT_LOBBY_UPDATE=7, PKT_ROOM_LIST=8)"
                  << ", Length: " << header->length 
                  << ", Magic: 0x" << std::hex << header->magic << std::dec
                  << ", Version: " << header->version << "\n";

        // Procesar según tipo
        switch (header->type)
        {
            case PKT_WELCOME:
            {
                if (received >= static_cast<int>(sizeof(NetHeader) + sizeof(NetWelcomePacket)))
                {
                    NetWelcomePacket* welcome = reinterpret_cast<NetWelcomePacket*>(buffer + sizeof(NetHeader));
                    localPlayerId = welcome->playerId;
                    hasPlayerId   = true;

                    std::cout << "[CLIENT] Welcome received. playerId=" << localPlayerId << "\n";
                    
                    // Enviar confirmación al servidor con header
                    alignas(64) char ackBuffer[sizeof(NetHeader) + sizeof(NetPlayerUpdatePacket)];
                    
                    // Header
                    NetHeader* ackHeader = reinterpret_cast<NetHeader*>(ackBuffer);
                    ackHeader->magic = NET_MAGIC;
                    ackHeader->version = NET_VERSION;
                    ackHeader->type = PKT_ACK_WELCOME;
                    ackHeader->length = sizeof(NetPlayerUpdatePacket);
                    ackHeader->sessionToken = 0;
                    
                    // Payload
                    NetPlayerUpdatePacket* ackPayload = reinterpret_cast<NetPlayerUpdatePacket*>(ackBuffer + sizeof(NetHeader));
                    ackPayload->playerId = localPlayerId; // Usar el ID asignado por el servidor
                    ackPayload->px = 0.0f;
                    ackPayload->py = 0.0f;
                    ackPayload->pz = 0.0f;
                    ackPayload->vx = 0.0f;
                    ackPayload->vy = 0.0f;
                    ackPayload->vz = 0.0f;
                    ackPayload->rotation = 0.0f;
                    
                    sendto(
                        socketFd,
                        ackBuffer,
                        sizeof(ackBuffer),
                        0,
                        (sockaddr*)&serverAddr,
                        sizeof(serverAddr)
                    );
                    
                    std::cout << "[CLIENT] Sent ACK to server with playerId=" << localPlayerId << "\n";
                }
                break;
            }

            case PKT_STATE:
            {
                if (received >= static_cast<int>(sizeof(NetHeader) + sizeof(NetStatePacket)))
                {
                    std::memcpy(&gameState, buffer + sizeof(NetHeader), sizeof(NetStatePacket));
                    std::cout << "[CLIENT] NetStatePacket received\n";
                }
                break;
            }

            case PKT_LOBBY_UPDATE:
            {
                if (received >= static_cast<int>(sizeof(NetHeader) + sizeof(NetLobbyUpdatePacket)))
                {
                    std::memcpy(&lobbyState, buffer + sizeof(NetHeader), sizeof(NetLobbyUpdatePacket));
                    std::cout << "[CLIENT] NetLobbyUpdatePacket received\n";
                }
                break;
            }

            case PKT_ROOM_LIST:
            {
                std::cout << "[CLIENT] DEBUG: Processing PKT_ROOM_LIST packet\n";
                std::cout << "[CLIENT] DEBUG: received=" << received 
                          << ", expected at least=" << (sizeof(NetHeader) + sizeof(NetRoomListPacket)) << "\n";
                
                if (received >= static_cast<int>(sizeof(NetHeader) + sizeof(NetRoomListPacket)))
                {
                    std::memcpy(&roomList, buffer + sizeof(NetHeader), sizeof(NetRoomListPacket));
                    std::cout << "[CLIENT] NetRoomListPacket received: " << roomList.roomCount << " rooms available\n";
                    for (uint32_t i = 0; i < roomList.roomCount; i++)
                    {
                        const auto& room = roomList.rooms[i];
                        std::cout << "[CLIENT]   Room " << i << ": ID=" << room.roomId 
                                  << ", Name='" << room.roomName << "', Players=" << room.playerCount 
                                  << "/" << room.maxPlayers << ", Private=" << (room.isPrivate ? "Yes" : "No") << "\n";
                    }
                }
                else
                {
                    std::cout << "[CLIENT] ERROR: PKT_ROOM_LIST packet too small: " << received 
                              << " bytes, expected at least " << (sizeof(NetHeader) + sizeof(NetRoomListPacket)) << " bytes\n";
                }
                break;
            }

            case PKT_ROOM_UPDATE:
            {
                if (received >= static_cast<int>(sizeof(NetHeader) + sizeof(NetRoomUpdatePacket)))
                {
                    std::memcpy(&roomUpdate, buffer + sizeof(NetHeader), sizeof(NetRoomUpdatePacket));
                    std::cout << "[CLIENT] NetRoomUpdatePacket received - RoomID: " << roomUpdate.roomInfo.roomId
                              << ", Name: '" << roomUpdate.roomInfo.roomName << "'"
                              << ", Players: " << roomUpdate.roomInfo.playerCount << "/" << roomUpdate.roomInfo.maxPlayers
                              << ", isInGame: " << (roomUpdate.roomInfo.isInGame ? "YES" : "NO") << "\n";
                    
                    // Loggear información de cada jugador en la sala
                    for (uint32_t i = 0; i < roomUpdate.roomInfo.playerCount && i < MAX_PLAYERS_PER_ROOM; i++)
                    {
                        const auto& player = roomUpdate.roomInfo.players[i];
                        std::cout << "[CLIENT]   Player " << i << ": ID=" << player.playerId
                                  << ", Name='" << player.playerName << "'"
                                  << ", isHost=" << (player.isHost ? "Yes" : "No")
                                  << ", isReady=" << (player.isReady ? "Yes" : "No") << "\n";
                    }
                    
                    // Si el juego ha comenzado, loggear prominentemente
                    if (roomUpdate.roomInfo.isInGame)
                    {
                        std::cout << "[CLIENT] *** GAME STARTED! Room " << roomUpdate.roomInfo.roomId << " is now in game! ***\n";
                    }
                }
                break;
            }

            case PKT_ITEM_USED:
            {
                if (received >= static_cast<int>(sizeof(NetHeader) + sizeof(NetItemUsedPacket)))
                {
                    NetItemUsedPacket itemPkt;
                    std::memcpy(&itemPkt, buffer + sizeof(NetHeader), sizeof(NetItemUsedPacket));
                    itemsUsed.push_back(itemPkt);
                    std::cout << "[CLIENT] Item used - Player " << itemPkt.playerId << " used item ID " << itemPkt.itemId << "\n";
                }
                break;
            }

            case PKT_PROJECTILE_STATE:
            {
                if (received >= static_cast<int>(sizeof(NetHeader) + sizeof(NetProjectileStatePacket)))
                {
                    std::memcpy(&projectileState, buffer + sizeof(NetHeader), sizeof(NetProjectileStatePacket));
                    std::cout << "[CLIENT] Projectile state received - " << projectileState.projectileCount << " projectiles\n";
                }
                break;
            }

            case PKT_PROJECTILE_HIT:
            {
                if (received >= static_cast<int>(sizeof(NetHeader) + sizeof(NetProjectileHitPacket)))
                {
                    NetProjectileHitPacket hit;
                    std::memcpy(&hit, buffer + sizeof(NetHeader), sizeof(NetProjectileHitPacket));
                    projectileHits.push_back(hit);
                    std::cout << "[CLIENT] Projectile hit received - projectile " << hit.projectileId 
                              << " hit player " << hit.targetId << "\n";
                }
                break;
            }

            case PKT_FINAL_RESULTS:
            {
                if (received >= static_cast<int>(sizeof(NetHeader) + sizeof(NetFinalResultsPacket)))
                {
                    std::memcpy(&finalResults, buffer + sizeof(NetHeader), sizeof(NetFinalResultsPacket));
                    std::cout << "[CLIENT] Final results received - " << finalResults.playerCount 
                              << " players, allFinished=" << (finalResults.allPlayersFinished ? "Yes" : "No") << "\n";
                    
                    // Loggear los resultados de cada jugador
                    for (uint32_t i = 0; i < finalResults.playerCount; i++)
                    {
                        const auto& result = finalResults.results[i];
                        std::cout << "[CLIENT]   Player " << result.playerId << " (" << result.playerName 
                                  << "): Position " << result.position 
                                  << ", Time: " << result.finishTime << " ms"
                                  << ", Finished: " << (result.didFinish ? "Yes" : "No") << "\n";
                    }
                }
                break;
            }

            case PKT_RACE_COUNTDOWN:
            {
                if (received >= static_cast<int>(sizeof(NetHeader) + sizeof(NetRaceCountdownPacket)))
                {
                    std::memcpy(&raceCountdown, buffer + sizeof(NetHeader), sizeof(NetRaceCountdownPacket));
                    hasRaceCountdown = true;
                    std::cout << "[CLIENT] Race countdown received - Room: " << raceCountdown.roomId 
                              << ", Time: " << raceCountdown.countdownSeconds << " seconds"
                              << ", Active: " << (raceCountdown.isActive ? "Yes" : "No") << "\n";
                }
                break;
            }

            default:
                std::cout << "[CLIENT] Unknown packet type: " << header->type << "\n";
                break;
        }
    }
}

// SendInput eliminado - usar SendPlayerState en su lugar

NetStatePacket& Client::GetGameState()
{
    return gameState;
}

NetLobbyUpdatePacket& Client::GetLobbyState()
{
    return lobbyState;
}

NetRoomListPacket& Client::GetRoomList()
{
    return roomList;
}

NetRoomUpdatePacket& Client::GetRoomUpdate()
{
    return roomUpdate;
}

std::vector<NetItemUsedPacket>& Client::GetItemsUsed()
{
    return itemsUsed;
}

NetProjectileStatePacket& Client::GetProjectileState()
{
    return projectileState;
}

void Client::SendBotUpdate(const NetBotUpdatePacket& pkt)
{
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetBotUpdatePacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_BOT_UPDATE;
    header->length = sizeof(NetBotUpdatePacket);
    header->sessionToken = 0;
    
    // Payload
    NetBotUpdatePacket* payload = reinterpret_cast<NetBotUpdatePacket*>(buffer + sizeof(NetHeader));
    *payload = pkt;
    
    sendto(
        socketFd,
        buffer,
        sizeof(buffer),
        0,
        (sockaddr*)&serverAddr,
        sizeof(serverAddr)
    );
}

void Client::SendPlayerState(const NetPlayerUpdatePacket& pkt)
{
    // No enviar paquetes hasta tener un ID asignado por el servidor
    if (!hasPlayerId)
    {
        std::cout << "[CLIENT] WARNING: Attempted to send player state without playerId. Ignoring.\n";
        return;
    }
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetPlayerUpdatePacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_PLAYER_UPDATE;
    header->length = sizeof(NetPlayerUpdatePacket);
    header->sessionToken = 0;
    
    // Payload
    NetPlayerUpdatePacket* payload = reinterpret_cast<NetPlayerUpdatePacket*>(buffer + sizeof(NetHeader));
    *payload = pkt;
    
    sendto(
        socketFd,
        buffer,
        sizeof(buffer),
        0,
        (sockaddr*)&serverAddr,
        sizeof(serverAddr)
    );
}

void Client::SendPlayerName(const char* playerName)
{
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetLobbyJoinPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_LOBBY_JOIN;
    header->length = sizeof(NetLobbyJoinPacket);
    header->sessionToken = 0;
    
    // Payload
    NetLobbyJoinPacket* payload = reinterpret_cast<NetLobbyJoinPacket*>(buffer + sizeof(NetHeader));
    strncpy(payload->playerName, playerName, sizeof(payload->playerName) - 1);
    payload->playerName[sizeof(payload->playerName) - 1] = '\0';
    
    sendto(
        socketFd,
        buffer,
        sizeof(buffer),
        0,
        (sockaddr*)&serverAddr,
        sizeof(serverAddr)
    );
}

void Client::SendPacket(const void* data, size_t size)
{
    sendto(
        socketFd,
        reinterpret_cast<const char*>(data),
        size,
        0,
        (sockaddr*)&serverAddr,
        sizeof(serverAddr)
    );
}

void Client::SendItemUsed(const NetItemUsedPacket& pkt)
{
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetItemUsedPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_ITEM_USED;
    header->length = sizeof(NetItemUsedPacket);
    header->sessionToken = 0;
    
    // Payload
    NetItemUsedPacket* payload = reinterpret_cast<NetItemUsedPacket*>(buffer + sizeof(NetHeader));
    *payload = pkt;
    
    sendto(
        socketFd,
        buffer,
        sizeof(buffer),
        0,
        (sockaddr*)&serverAddr,
        sizeof(serverAddr)
    );
}

void Client::SendProjectileState(const NetProjectileStatePacket& pkt)
{
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetProjectileStatePacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_PROJECTILE_STATE;
    header->length = sizeof(NetProjectileStatePacket);
    header->sessionToken = 0;
    
    // Payload
    NetProjectileStatePacket* payload = reinterpret_cast<NetProjectileStatePacket*>(buffer + sizeof(NetHeader));
    *payload = pkt;
    
    sendto(
        socketFd,
        buffer,
        sizeof(buffer),
        0,
        (sockaddr*)&serverAddr,
        sizeof(serverAddr)
    );
}

void Client::SendProjectileHit(const NetProjectileHitPacket& pkt)
{
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetProjectileHitPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_PROJECTILE_HIT;
    header->length = sizeof(NetProjectileHitPacket);
    header->sessionToken = 0;
    
    // Payload
    NetProjectileHitPacket* payload = reinterpret_cast<NetProjectileHitPacket*>(buffer + sizeof(NetHeader));
    *payload = pkt;
    
    sendto(
        socketFd,
        buffer,
        sizeof(buffer),
        0,
        (sockaddr*)&serverAddr,
        sizeof(serverAddr)
    );
}

std::vector<NetProjectileHitPacket>& Client::GetProjectileHits()
{
    return projectileHits;
}

NetFinalResultsPacket& Client::GetFinalResults()
{
    return finalResults;
}

NetRaceCountdownPacket& Client::GetRaceCountdown()
{
    return raceCountdown;
}
