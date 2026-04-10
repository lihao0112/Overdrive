#include "Server.h"
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
#include <cstring>
#include <arpa/inet.h>
#include <algorithm>
#include <random>
#include "shared_physics/CarPhysics.h"

// Paso fijo del servidor
constexpr float SERVER_DT = 1.0f / 60.0f;

// Obtener tiempo actual en segundos
double Server::getCurrentTime() const
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

// Eliminar clientes inactivos (sin paquetes por más de CLIENT_TIMEOUT segundos)
void Server::removeInactiveClients()
{
    double now = getCurrentTime();
    
    for (auto it = clients.begin(); it != clients.end(); )
    {
        if (now - it->second.lastPacketTime > CLIENT_TIMEOUT)
        {
            std::cout << "[SERVER] Client " << it->second.state.playerId 
                      << " timed out - removing\n";
            it = clients.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

bool Server::Start(uint16_t port)
{
    socketFd = socket(AF_INET, SOCK_DGRAM, 0);
    if (socketFd < 0) return false;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(socketFd, (sockaddr*)&addr, sizeof(addr)) < 0)
        return false;

    std::cout << "[SERVER] Listening on UDP " << port << "\n";
    return true;
}

void Server::Run()
{
    while (true)
    {
        processInput();
        removeInactiveClients();  // Eliminar clientes que no responden
        
        double now = getCurrentTime();
        
        // Enviar lista de salas periódicamente
        if (now - lastRoomListUpdate >= ROOM_LIST_UPDATE_INTERVAL)
        {
            broadcastRoomList();
            lastRoomListUpdate = now;
        }
        
        // Solo enviar estado del juego si la carrera ha empezado
        if (raceStarted)
        {
            broadcastState();
            
            // Verificar timeout de carrera si está activo
            if (raceTimeoutActive)
            {
                // Enviar actualización periódica del countdown (cada 0.5 segundos)
                static double lastCountdownUpdate = 0.0;
                if (now - lastCountdownUpdate >= 0.5)
                {
                    double elapsed = now - raceTimeoutStart;
                    float remaining = std::max(0.0f, static_cast<float>(raceTimeoutDuration - elapsed));
                    
                    // Enviar countdown a todas las salas activas
                    for (auto& [roomId, room] : rooms)
                    {
                        if (room.isInGame)
                        {
                            broadcastRaceCountdown(roomId, remaining, true);
                        }
                    }
                    
                    lastCountdownUpdate = now;
                }
                
                if (now - raceTimeoutStart >= raceTimeoutDuration)
                {
                    std::cout << "[SERVER] Race timeout expired after " << raceTimeoutDuration 
                              << " seconds. Forcing race end.\n";
                    
                    // Finalizar carrera para todos los jugadores en salas activas
                    forceRaceEndForAllRooms();
                    raceTimeoutActive = false;
                    
                    // Enviar countdown final (0 segundos, inactivo)
                    for (auto& [roomId, room] : rooms)
                    {
                        if (room.isInGame)
                        {
                            broadcastRaceCountdown(roomId, 0.0f, false);
                        }
                    }
                }
            }
        }
        else
        {
            // Enviar estado del lobby
            broadcastLobbyState();
            
            // NOTA: Ya no iniciamos automáticamente la carrera cuando hay 2 jugadores
            // La carrera solo debe iniciarse cuando el host de una sala lo solicite
            // o cuando todos los jugadores en una sala estén listos
        }
        
        usleep(16000);
    }
}

void Server::processInput()
{
    double now = getCurrentTime();
    
    while (true)
    {
        sockaddr_in clientAddr{};
        socklen_t len = sizeof(clientAddr);
        char buffer[2048];

        int bytes = recvfrom(
            socketFd,
            buffer,
            sizeof(buffer),
            MSG_DONTWAIT,
            (sockaddr*)&clientAddr,
            &len
        );

        if (bytes <= 0)
            break;

        // ============================
        // VALIDAR HEADER
        // ============================
        if (bytes < static_cast<int>(sizeof(NetHeader)))
        {
            std::cout << "[SERVER] Packet too small for header: " << bytes << " bytes\n";
            continue;
        }

        NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
        if (header->magic != NET_MAGIC)
        {
            std::cout << "[SERVER] Invalid magic number: " << header->magic << " (expected " << NET_MAGIC << ")\n";
            continue;
        }

        if (header->version != NET_VERSION)
        {
            std::cout << "[SERVER] Unsupported protocol version: " << header->version << "\n";
            continue;
        }

        // ============================
        // IDENTIFICAR CLIENTE
        // ============================
        ClientKey key{
            clientAddr.sin_addr.s_addr,
            ntohs(clientAddr.sin_port)
        };

        // ============================
        // NUEVO CLIENTE (solo para paquetes HELLO)
        // ============================
        if (clients.find(key) == clients.end())
        {
            // Solo crear cliente si es un paquete HELLO
            if (header->type == PKT_HELLO)
            {
                ClientInfo info{};
                info.addr = clientAddr;
                info.state.playerId = nextPlayerId++;
                info.lastPacketTime = now;

                // Posición inicial
                NetVec3 spawn = GetSpawnPosition(info.state.playerId);

                info.state.px = spawn.x;
                info.state.py = spawn.y;
                info.state.pz = spawn.z;

                info.state.vx = 0.0f;
                info.state.vy = 0.0f;
                info.state.vz = 0.0f;
                info.state.rotation = 0.0f;

                clients[key] = info;

                // Enviar ID al cliente con header
                alignas(64) char welcomeBuffer[sizeof(NetHeader) + sizeof(NetWelcomePacket)];
                
                // Header
                NetHeader* welcomeHeader = reinterpret_cast<NetHeader*>(welcomeBuffer);
                welcomeHeader->magic = NET_MAGIC;
                welcomeHeader->version = NET_VERSION;
                welcomeHeader->type = PKT_WELCOME;
                welcomeHeader->length = sizeof(NetWelcomePacket);
                welcomeHeader->sessionToken = 0; // Token 0 por ahora
                
                // Payload
                NetWelcomePacket* welcome = reinterpret_cast<NetWelcomePacket*>(welcomeBuffer + sizeof(NetHeader));
                welcome->playerId = info.state.playerId;

                sendto(socketFd, welcomeBuffer, sizeof(welcomeBuffer), 0,
                       (sockaddr*)&clientAddr, sizeof(clientAddr));

                // Obtener IP y puerto del cliente para logging
                char clientIp[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &clientAddr.sin_addr, clientIp, sizeof(clientIp));
                uint16_t clientPort = ntohs(clientAddr.sin_port);
                
                std::cout << "[SERVER] New client connected from " << clientIp << ":" << clientPort 
                          << ". Assigned ID " << info.state.playerId 
                          << " (nextPlayerId=" << nextPlayerId << ")\n";
            }
            else
            {
                // Ignorar paquetes de clientes desconocidos que no sean HELLO
                std::cout << "[SERVER] Ignoring packet from unknown client (type=" << header->type << ")\n";
                continue;
            }
        }

        // Actualizar timestamp del cliente
        clients[key].lastPacketTime = now;

        // ============================
        // ACTUALIZACIÓN DE JUGADOR (ACK de WELCOME o keep-alive)
        // ============================
        if (header->type == PKT_ACK_WELCOME || header->type == PKT_PLAYER_UPDATE)
        {
            if (bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetPlayerUpdatePacket)))
            {
                NetPlayerUpdatePacket* pkt = reinterpret_cast<NetPlayerUpdatePacket*>(buffer + sizeof(NetHeader));
                auto& client = clients[key];

                // Si el cliente acaba de conectarse y envía playerId=0, podría ser el ACK del handshake
                if (pkt->playerId == 0)
                {
                    // Verificar si es un ACK de handshake (posición 0,0,0)
                    if (pkt->px == 0.0f && pkt->py == 0.0f && pkt->pz == 0.0f &&
                        pkt->vx == 0.0f && pkt->vy == 0.0f && pkt->vz == 0.0f &&
                        pkt->rotation == 0.0f)
                    {
                        std::cout << "[SERVER] Received ACK from new client " << client.state.playerId 
                                  << ". Handshake complete.\n";
                        client.lastPacketTime = now; // Refrescar tiempo
                        continue;
                    }
                }

                // Validar que el ID del paquete coincida con el ID asignado por el servidor
                if (pkt->playerId != client.state.playerId)
                {
                    std::cout << "[SERVER] WARNING: Player ID mismatch! Packet claims " 
                              << pkt->playerId << " but server has " << client.state.playerId 
                              << ". Ignoring packet.\n";
                    continue;
                }

                // Actualizar estado del jugador (NO sobrescribir el playerId)
                client.state.px = pkt->px;
                client.state.py = pkt->py;
                client.state.pz = pkt->pz;

                client.state.vx = pkt->vx;
                client.state.vy = pkt->vy;
                client.state.vz = pkt->vz;

                client.state.rotation = pkt->rotation;
                
                std::cout << "[SERVER] Received NetPlayerUpdatePacket from player " 
                          << pkt->playerId << " (keep-alive)\n";
            }
        }

        // ============================
        // UNIÓN AL LOBBY (NOMBRE DE JUGADOR)
        // ============================
        else if (header->type == PKT_LOBBY_JOIN && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetLobbyJoinPacket)))
        {
            auto* pkt = reinterpret_cast<NetLobbyJoinPacket*>(buffer + sizeof(NetHeader));
            auto& client = clients[key];
            
            // Guardar nombre del jugador
            strncpy(client.playerName, pkt->playerName, sizeof(client.playerName) - 1);
            client.playerName[sizeof(client.playerName) - 1] = '\0';
            
            std::cout << "[SERVER] Player " << client.state.playerId 
                      << " set name to: " << client.playerName << "\n";
        }
        // ============================
        // PLAYER HELLO (con persistentId)
        // ============================
        else if (header->type == PKT_PLAYER_HELLO && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetPlayerHelloPacket)))
        {
            auto* pkt = reinterpret_cast<NetPlayerHelloPacket*>(buffer + sizeof(NetHeader));
            auto& client = clients[key];
            
            // Guardar persistentId y nombre del jugador
            client.persistentId = pkt->persistentId;
            strncpy(client.playerName, pkt->playerName, sizeof(client.playerName) - 1);
            client.playerName[sizeof(client.playerName) - 1] = '\0';
            
            std::cout << "[SERVER] Player " << client.state.playerId 
                      << " sent hello with persistentId=" << pkt->persistentId 
                      << ", name='" << pkt->playerName << "'\n";
        }
        // ============================
        // ACTUALIZACIÓN DE BOTS (HOST)
        // ============================
        else if (header->type == PKT_BOT_UPDATE && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetBotUpdatePacket)))
        {
            auto* pkt = reinterpret_cast<NetBotUpdatePacket*>(buffer + sizeof(NetHeader));

            for (uint32_t i = 0; i < pkt->botCount; ++i)
            {
                const auto& b = pkt->bots[i];
                botStates[b.botId] = b;
            }
        }
        // ============================
        // COMANDOS DE SALAS
        // ============================
        else if (header->type == PKT_CREATE_ROOM && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetCreateRoomPacket)))
        {
            std::cout << "[SERVER] Received NetCreateRoomPacket from player " 
                      << clients[key].state.playerId << std::endl;
            
            auto* pkt = reinterpret_cast<NetCreateRoomPacket*>(buffer + sizeof(NetHeader));
            auto& client = clients[key];
            
            std::cout << "[SERVER] Creating room: Name='" << pkt->roomName 
                      << "', MaxPlayers=" << pkt->maxPlayers 
                      << ", Private=" << (pkt->isPrivate ? "Yes" : "No") << std::endl;
            
            uint32_t roomId = createRoom(pkt->roomName, pkt->maxPlayers, pkt->isPrivate, pkt->password);
            if (roomId != 0)
            {
                std::cout << "[SERVER] Room created successfully with ID: " << roomId << std::endl;
                // El creador se une automáticamente a la sala
                joinRoom(roomId, client.state.playerId, pkt->password);
            }
            else
            {
                std::cout << "[SERVER] Failed to create room!" << std::endl;
            }
        }
        else if (header->type == PKT_JOIN_ROOM && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetJoinRoomPacket)))
        {
            auto* pkt = reinterpret_cast<NetJoinRoomPacket*>(buffer + sizeof(NetHeader));
            auto& client = clients[key];
            
            joinRoom(pkt->roomId, client.state.playerId, pkt->password);
        }
        else if (header->type == PKT_LEAVE_ROOM && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetLeaveRoomPacket)))
        {
            auto* pkt = reinterpret_cast<NetLeaveRoomPacket*>(buffer + sizeof(NetHeader));
            auto& client = clients[key];
            
            // Validar que el ID del paquete coincida con el ID del cliente
            if (pkt->playerId != client.state.playerId)
            {
                std::cout << "[SERVER] WARNING: LeaveRoom ID mismatch! Packet claims " 
                          << pkt->playerId << " but client has " << client.state.playerId 
                          << ". Ignoring packet.\n";
                continue;
            }
            
            leaveRoom(pkt->playerId);
        }
        else if (header->type == PKT_KICK_PLAYER && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetKickPlayerPacket)))
        {
            auto* pkt = reinterpret_cast<NetKickPlayerPacket*>(buffer + sizeof(NetHeader));
            auto& client = clients[key];
            
            kickPlayer(client.state.playerId, pkt->targetPlayerId);
        }
        else if (header->type == PKT_START_GAME && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetStartGamePacket)))
        {
            auto* pkt = reinterpret_cast<NetStartGamePacket*>(buffer + sizeof(NetHeader));
            startGame(pkt->roomId, pkt->raceLapCount, pkt->mapSeed, pkt->mapId);
        }
        else if (header->type == PKT_PLAYER_READY && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetPlayerReadyPacket)))
        {
            auto* pkt = reinterpret_cast<NetPlayerReadyPacket*>(buffer + sizeof(NetHeader));
            auto& client = clients[key];
            
            // Validar que el ID del paquete coincida con el ID del cliente
            if (pkt->playerId != client.state.playerId)
            {
                std::cout << "[SERVER] WARNING: PlayerReady ID mismatch! Packet claims " 
                          << pkt->playerId << " but client has " << client.state.playerId 
                          << ". Ignoring packet.\n";
                continue;
            }
            
            client.isReady = pkt->isReady;
            std::cout << "[SERVER] Player " << pkt->playerId 
                      << " ready state: " << (pkt->isReady ? "Ready" : "Not Ready") << "\n";
            
            // Enviar actualización de sala si está en una
            if (client.roomId != 0)
            {
                broadcastRoomUpdate(client.roomId);
            }
        }
        // ============================
        // ITEM USADO (REENVIARLO A TODOS)
        // ============================
        else if (header->type == PKT_ITEM_USED && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetItemUsedPacket)))
        {
            auto* pkt = reinterpret_cast<NetItemUsedPacket*>(buffer + sizeof(NetHeader));
            auto& client = clients[key];
            
            // Validar que el ID del jugador coincida
            if (pkt->playerId != client.state.playerId)
            {
                std::cout << "[SERVER] WARNING: ItemUsed ID mismatch! Packet claims " 
                          << pkt->playerId << " but client has " << client.state.playerId 
                          << ". Ignoring packet.\n";
                continue;
            }
            
            std::cout << "[SERVER] Player " << pkt->playerId 
                      << " used item ID " << pkt->itemId << " (type=" << static_cast<int>(pkt->itemType) << ")\n";
            
            // Reenviar a TODOS los clientes EXCEPTO el que lo envió
            broadcastItemUsed(*pkt, key);
        }
        // ============================
        // ESTADO DE PROYECTILES (REENVIARLO A TODOS)
        // ============================
        else if (header->type == PKT_PROJECTILE_STATE && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetProjectileStatePacket)))
        {
            auto* pkt = reinterpret_cast<NetProjectileStatePacket*>(buffer + sizeof(NetHeader));
            
            std::cout << "[SERVER] Received projectile state with " << pkt->projectileCount 
                      << " projectiles from player " << clients[key].state.playerId << "\n";
            
            // Reenviar a TODOS los clientes EXCEPTO el que lo envió
            broadcastProjectileState(*pkt, key);
        }
        // ============================
        // IMPACTO DE PROYECTIL (REENVIARLO A TODOS)
        // ============================
        else if (header->type == PKT_PROJECTILE_HIT && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetProjectileHitPacket)))
        {
            auto* pkt = reinterpret_cast<NetProjectileHitPacket*>(buffer + sizeof(NetHeader));
            auto& client = clients[key];
            
            // Validar que el ID del jugador lanzador coincida
            if (pkt->shooterId != client.state.playerId)
            {
                std::cout << "[SERVER] WARNING: ProjectileHit shooter ID mismatch! Packet claims " 
                          << pkt->shooterId << " but client has " << client.state.playerId 
                          << ". Ignoring packet.\n";
                continue;
            }
            
            std::cout << "[SERVER] Projectile " << pkt->projectileId << " from player " << pkt->shooterId 
                      << " hit player " << pkt->targetId << " with item " << pkt->itemId << "\n";
            
            // Reenviar a TODOS los clientes EXCEPTO el que lo envió
            broadcastProjectileHit(*pkt, key);
        }
        // ============================
        // CARRERA TERMINADA
        // ============================
        else if (header->type == PKT_RACE_FINISHED && bytes >= static_cast<int>(sizeof(NetHeader) + sizeof(NetRaceFinishedPacket)))
        {
            auto* pkt = reinterpret_cast<NetRaceFinishedPacket*>(buffer + sizeof(NetHeader));
            auto& client = clients[key];
            
            // Validar que el ID del jugador coincida
            if (pkt->playerId != client.state.playerId)
            {
                std::cout << "[SERVER] WARNING: RaceFinished ID mismatch! Packet claims " 
                          << pkt->playerId << " but client has " << client.state.playerId 
                          << ". Ignoring packet.\n";
                continue;
            }
            
            std::cout << "[SERVER] Player " << pkt->playerId << " (" << client.playerName 
                      << ") finished race in " << pkt->finishTime << " ms with " 
                      << pkt->totalLaps << " laps\n";
            
            // Manejar la finalización de carrera
            handleRaceFinished(*pkt, key);
        }
    }
}


void Server::broadcastState()
{
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetStatePacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_STATE;
    header->length = sizeof(NetStatePacket);
    header->sessionToken = 0;
    
    // Payload
    NetStatePacket* packet = reinterpret_cast<NetStatePacket*>(buffer + sizeof(NetHeader));
    packet->playerCount = 0;
    packet->botCount = 0;

    // ======================
    // JUGADORES
    // ======================
    for (auto& [_, client] : clients)
    {
        if (packet->playerCount >= MAX_PLAYERS)
            break;

        packet->players[packet->playerCount++] = client.state;
    }

    // ======================
    // BOTS (REENVIADOS)
    // ======================
    for (auto& [id, bot] : botStates)
    {
        if (packet->botCount >= MAX_BOTS)
            break;

        packet->bots[packet->botCount++] = bot;
    }

    // ======================
    // ENVIAR A TODOS
    // ======================
    for (auto& [_, client] : clients)
    {
        sendto(
            socketFd,
            buffer,
            sizeof(buffer),
            0,
            (sockaddr*)&client.addr,
            sizeof(client.addr)
        );
    }
}

void Server::broadcastLobbyState()
{
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetLobbyUpdatePacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_LOBBY_UPDATE;
    header->length = sizeof(NetLobbyUpdatePacket);
    header->sessionToken = 0;
    
    // Payload
    NetLobbyUpdatePacket* packet = reinterpret_cast<NetLobbyUpdatePacket*>(buffer + sizeof(NetHeader));
    packet->playerCount = 0;
    packet->countdownTimer = 0.0f; // No usamos temporizador
    packet->raceStarted = raceStarted;
    
    // Llenar información de jugadores en el lobby
    for (auto& [_, client] : clients)
    {
        if (packet->playerCount >= MAX_PLAYERS)
            break;
            
        NetLobbyPlayerInfo& playerInfo = packet->players[packet->playerCount++];
        playerInfo.playerId = client.state.playerId;
        
        // Usar nombre por defecto si no hay nombre
        if (strlen(client.playerName) > 0)
        {
            strncpy(playerInfo.playerName, client.playerName, sizeof(playerInfo.playerName) - 1);
            playerInfo.playerName[sizeof(playerInfo.playerName) - 1] = '\0';
        }
        else
        {
            snprintf(playerInfo.playerName, sizeof(playerInfo.playerName), "Player %u", client.state.playerId);
        }
    }
    
    // Enviar a todos los clientes
    for (auto& [_, client] : clients)
    {
        sendto(
            socketFd,
            buffer,
            sizeof(buffer),
            0,
            (sockaddr*)&client.addr,
            sizeof(client.addr)
        );
    }
}

// =======================
// Funciones de utilidad
// =======================
ClientKey Server::findClientKeyByPlayerId(uint32_t playerId) const
{
    for (const auto& [key, client] : clients)
    {
        if (client.state.playerId == playerId)
        {
            return key;
        }
    }
    return ClientKey{0, 0};
}

ClientInfo* Server::findClientByPlayerId(uint32_t playerId)
{
    for (auto& [key, client] : clients)
    {
        if (client.state.playerId == playerId)
        {
            return &client;
        }
    }
    return nullptr;
}

RoomInfo* Server::findRoomByPlayerId(uint32_t playerId)
{
    for (auto& [roomId, room] : rooms)
    {
        if (room.hasPlayer(playerId))
        {
            return &room;
        }
    }
    return nullptr;
}

// =======================
// Funciones de manejo de salas
// =======================
uint32_t Server::createRoom(const char* name, uint32_t maxPlayers, bool isPrivate, const char* password)
{
    if (rooms.size() >= MAX_ROOMS)
    {
        std::cout << "[SERVER] Cannot create room: maximum rooms reached\n";
        return 0;
    }
    
    uint32_t roomId = nextRoomId++;
    rooms.emplace(roomId, RoomInfo(roomId, name, maxPlayers, isPrivate, password));
    
    std::cout << "[SERVER] Room created: ID=" << roomId 
              << ", Name='" << name << "', MaxPlayers=" << maxPlayers 
              << ", Private=" << (isPrivate ? "Yes" : "No") << "\n";
    
    return roomId;
}

bool Server::joinRoom(uint32_t roomId, uint32_t playerId, const char* password)
{
    auto roomIt = rooms.find(roomId);
    if (roomIt == rooms.end())
    {
        std::cout << "[SERVER] Room " << roomId << " not found\n";
        return false;
    }
    
    auto& room = roomIt->second;
    
    // Verificar contraseña si es privada
    if (room.isPrivate)
    {
        if (strcmp(password, room.password) != 0)
        {
            std::cout << "[SERVER] Wrong password for room " << roomId << "\n";
            return false;
        }
    }
    
    // Verificar si la sala está llena
    if (room.isFull())
    {
        std::cout << "[SERVER] Room " << roomId << " is full\n";
        return false;
    }
    
    // Verificar si el jugador ya está en una sala
    auto* client = findClientByPlayerId(playerId);
    if (!client)
    {
        std::cout << "[SERVER] Player " << playerId << " not found\n";
        return false;
    }
    
    // Salir de la sala actual si está en una
    if (client->roomId != 0)
    {
        leaveRoom(playerId);
    }
    
    // Unirse a la nueva sala
    if (room.addPlayer(playerId))
    {
        client->roomId = roomId;
        client->isReady = false;
        
        std::cout << "[SERVER] Player " << playerId << " joined room " << roomId << "\n";
        
        // Enviar actualización de sala a todos los jugadores en la sala
        broadcastRoomUpdate(roomId);
        return true;
    }
    
    return false;
}

bool Server::leaveRoom(uint32_t playerId)
{
    auto* client = findClientByPlayerId(playerId);
    if (!client || client->roomId == 0)
    {
        return false;
    }
    
    uint32_t roomId = client->roomId;
    auto roomIt = rooms.find(roomId);
    if (roomIt == rooms.end())
    {
        client->roomId = 0;
        return false;
    }
    
    auto& room = roomIt->second;
    room.removePlayer(playerId);
    client->roomId = 0;
    client->isReady = false;
    
    std::cout << "[SERVER] Player " << playerId << " left room " << roomId << "\n";
    
    // Si la sala queda vacía, eliminarla
    if (room.playerIds.empty())
    {
        rooms.erase(roomIt);
        std::cout << "[SERVER] Room " << roomId << " removed (empty)\n";
    }
    else
    {
        // Enviar actualización de sala a los jugadores restantes
        broadcastRoomUpdate(roomId);
    }
    
    return true;
}

bool Server::kickPlayer(uint32_t hostPlayerId, uint32_t targetPlayerId)
{
    auto* hostRoom = findRoomByPlayerId(hostPlayerId);
    if (!hostRoom || hostRoom->hostPlayerId != hostPlayerId)
    {
        std::cout << "[SERVER] Player " << hostPlayerId << " is not a host\n";
        return false;
    }
    
    if (hostPlayerId == targetPlayerId)
    {
        std::cout << "[SERVER] Host cannot kick themselves\n";
        return false;
    }
    
    if (!hostRoom->hasPlayer(targetPlayerId))
    {
        std::cout << "[SERVER] Target player " << targetPlayerId << " not in room\n";
        return false;
    }
    
    // Expulsar al jugador
    auto* targetClient = findClientByPlayerId(targetPlayerId);
    if (targetClient)
    {
        targetClient->roomId = 0;
        targetClient->isReady = false;
    }
    
    hostRoom->removePlayer(targetPlayerId);
    
    std::cout << "[SERVER] Player " << targetPlayerId << " kicked from room " 
              << hostRoom->roomId << " by host " << hostPlayerId << "\n";
    
    // Enviar actualización de sala
    broadcastRoomUpdate(hostRoom->roomId);
    
    return true;
}

bool Server::startGame(uint32_t roomId, uint32_t requestedLapCount, uint32_t requestedMapSeed, uint32_t requestedMapId)
{
    std::cout << "[SERVER] ========== START GAME REQUEST ==========\n";
    std::cout << "[SERVER] startGame() called for roomId=" << roomId << "\n";
    
    auto roomIt = rooms.find(roomId);
    if (roomIt == rooms.end())
    {
        std::cout << "[SERVER] ERROR: Room " << roomId << " not found!\n";
        return false;
    }
    
    auto& room = roomIt->second;
    
    // Verificar que haya al menos 1 jugador (el host)
    if (room.playerIds.size() < 1)
    {
        std::cout << "[SERVER] Cannot start game: room is empty\n";
        return false;
    }
    
    // El host puede iniciar el juego incluso si no todos están listos
    std::cout << "[SERVER] Starting game in room " << roomId 
              << " with " << room.playerIds.size() << " players:\n";
    
    // Loggear todos los jugadores que recibirán la actualización
    for (uint32_t playerId : room.playerIds)
    {
        auto* client = findClientByPlayerId(playerId);
        if (client)
        {
            char clientIp[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &client->addr.sin_addr, clientIp, sizeof(clientIp));
            uint16_t clientPort = ntohs(client->addr.sin_port);
            std::cout << "[SERVER]   - Player " << playerId << " (" << client->playerName 
                      << ") at " << clientIp << ":" << clientPort << "\n";
        }
    }
    
    uint32_t lapCount = requestedLapCount;
    if (lapCount < 1) lapCount = 1;
    else if (lapCount > 5) lapCount = 5;
    room.totalLaps = lapCount;

    if (requestedMapSeed != 0)
    {
        room.mapSeed = requestedMapSeed;
    }
    else
    {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<uint32_t> dist(1, 0xFFFFFFFF);
        room.mapSeed = dist(gen);
    }
    
    // Guardar el mapId (0-8)
    room.mapId = requestedMapId;
    
    room.isInGame = true;
    raceStarted = true;
    
    std::cout << "[SERVER] Game started successfully! isInGame=" << room.isInGame 
              << ", mapSeed=" << room.mapSeed << ", mapId=" << room.mapId 
              << ", totalLaps=" << room.totalLaps << "\n";
    std::cout << "[SERVER] Broadcasting room update with isInGame=true to all " 
              << room.playerIds.size() << " players...\n";
    
    // Enviar actualización de sala MÚLTIPLES VECES para asegurar entrega (UDP no confiable)
    for (int i = 0; i < 3; i++)
    {
        broadcastRoomUpdate(roomId);
        usleep(5000); // 5ms entre envíos
    }
    
    std::cout << "[SERVER] ========== START GAME COMPLETE ==========\n";
    
    return true;
}

// =======================
// Broadcast de información de salas
// =======================
void Server::broadcastRoomList()
{
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetRoomListPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_ROOM_LIST;
    header->length = sizeof(NetRoomListPacket);
    header->sessionToken = 0;
    
    // Payload
    NetRoomListPacket* packet = reinterpret_cast<NetRoomListPacket*>(buffer + sizeof(NetHeader));
    packet->roomCount = 0;
    
    // Llenar información de salas disponibles
    for (const auto& [roomId, room] : rooms)
    {
        if (packet->roomCount >= MAX_ROOMS)
            break;
            
        if (room.isInGame || room.isFull())
            continue; // No mostrar salas en juego o llenas
            
        NetRoomInfo& roomInfo = packet->rooms[packet->roomCount++];
        roomInfo.roomId = room.roomId;
        strncpy(roomInfo.roomName, room.roomName, sizeof(roomInfo.roomName) - 1);
        roomInfo.roomName[sizeof(roomInfo.roomName) - 1] = '\0';
        roomInfo.playerCount = static_cast<uint32_t>(room.playerIds.size());
        roomInfo.maxPlayers = room.maxPlayers;
        roomInfo.isPrivate = room.isPrivate;
        roomInfo.isInGame = room.isInGame;
        roomInfo.mapSeed = room.mapSeed;
        roomInfo.mapId = room.mapId;
        roomInfo.raceLapCount = room.totalLaps;
        
        // Llenar información de jugadores
        uint32_t playerInfoCount = 0;
        for (size_t i = 0; i < room.playerIds.size() && i < MAX_PLAYERS_PER_ROOM; i++)
        {
            uint32_t playerId = room.playerIds[i];
            auto* client = findClientByPlayerId(playerId);
            if (client)
            {
                NetRoomPlayerInfo& playerInfo = roomInfo.players[playerInfoCount++];
                playerInfo.playerId = playerId;
                strncpy(playerInfo.playerName, client->playerName, sizeof(playerInfo.playerName) - 1);
                playerInfo.playerName[sizeof(playerInfo.playerName) - 1] = '\0';
                playerInfo.isHost = (playerId == room.hostPlayerId);
                playerInfo.isReady = client->isReady;
            }
        }
        // Nota: playerCount ya está establecido arriba con el número total de jugadores
    }
    
    // Loggear información de salas
    std::cout << "[SERVER] Broadcasting room list: " << packet->roomCount << " rooms available\n";
    for (uint32_t i = 0; i < packet->roomCount; i++)
    {
        const auto& room = packet->rooms[i];
        std::cout << "[SERVER]   Room " << i << ": ID=" << room.roomId 
                  << ", Name='" << room.roomName << "', Players=" << room.playerCount 
                  << "/" << room.maxPlayers << ", Private=" << (room.isPrivate ? "Yes" : "No") << "\n";
    }
    
    // Enviar a TODOS los clientes (incluyendo los que están en salas)
    std::cout << "[SERVER] DEBUG: Sending PKT_ROOM_LIST (type=8) to " << clients.size() << " clients\n";
    for (const auto& [key, client] : clients)
    {
        // Obtener IP y puerto del cliente para logging
        char clientIp[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client.addr.sin_addr, clientIp, sizeof(clientIp));
        uint16_t clientPort = ntohs(client.addr.sin_port);
        
        std::cout << "[SERVER] DEBUG: Sending to client " << clientIp << ":" << clientPort 
                  << " (playerId=" << client.state.playerId << ")\n";
        
        sendto(
            socketFd,
            buffer,
            sizeof(buffer),
            0,
            (sockaddr*)&client.addr,
            sizeof(client.addr)
        );
    }
    
    std::cout << "[SERVER] Room list sent to " << clients.size() << " clients\n";
}

void Server::broadcastRoomUpdate(uint32_t roomId)
{
    auto roomIt = rooms.find(roomId);
    if (roomIt == rooms.end())
    {
        std::cout << "[SERVER] broadcastRoomUpdate: Room " << roomId << " not found!\n";
        return;
    }
    
    const auto& room = roomIt->second;
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetRoomUpdatePacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_ROOM_UPDATE;
    header->length = sizeof(NetRoomUpdatePacket);
    header->sessionToken = 0;
    
    // Payload
    NetRoomUpdatePacket* packet = reinterpret_cast<NetRoomUpdatePacket*>(buffer + sizeof(NetHeader));
    
    // Llenar información de la sala
    packet->roomInfo.roomId = room.roomId;
    strncpy(packet->roomInfo.roomName, room.roomName, sizeof(packet->roomInfo.roomName) - 1);
    packet->roomInfo.roomName[sizeof(packet->roomInfo.roomName) - 1] = '\0';
    packet->roomInfo.maxPlayers = room.maxPlayers;
    packet->roomInfo.isPrivate = room.isPrivate;
    packet->roomInfo.isInGame = room.isInGame;
    packet->roomInfo.mapSeed = room.mapSeed;
    packet->roomInfo.mapId = room.mapId;
    packet->roomInfo.raceLapCount = room.totalLaps;
    
    // Llenar información de jugadores
    packet->roomInfo.playerCount = 0;
    for (size_t i = 0; i < room.playerIds.size() && i < MAX_PLAYERS_PER_ROOM; i++)
    {
        uint32_t playerId = room.playerIds[i];
        auto* client = findClientByPlayerId(playerId);
        if (client)
        {
            NetRoomPlayerInfo& playerInfo = packet->roomInfo.players[packet->roomInfo.playerCount++];
            playerInfo.playerId = playerId;
            strncpy(playerInfo.playerName, client->playerName, sizeof(playerInfo.playerName) - 1);
            playerInfo.playerName[sizeof(playerInfo.playerName) - 1] = '\0';
            playerInfo.isHost = (playerId == room.hostPlayerId);
            playerInfo.isReady = client->isReady;
        }
    }
    
    // Log del paquete que se va a enviar
    std::cout << "[SERVER] broadcastRoomUpdate: Sending PKT_ROOM_UPDATE for room " << roomId 
              << " (isInGame=" << (packet->roomInfo.isInGame ? "true" : "false") 
              << ", playerCount=" << packet->roomInfo.playerCount << ")\n";
    
    // Enviar a todos los jugadores en la sala
    int sentCount = 0;
    for (uint32_t playerId : room.playerIds)
    {
        auto* client = findClientByPlayerId(playerId);
        if (client)
        {
            char clientIp[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &client->addr.sin_addr, clientIp, sizeof(clientIp));
            uint16_t clientPort = ntohs(client->addr.sin_port);
            
            ssize_t bytesSent = sendto(
                socketFd,
                buffer,
                sizeof(buffer),
                0,
                (sockaddr*)&client->addr,
                sizeof(client->addr)
            );
            
            if (bytesSent > 0)
            {
                sentCount++;
                std::cout << "[SERVER]   -> Sent " << bytesSent << " bytes to player " << playerId 
                          << " (" << client->playerName << ") at " << clientIp << ":" << clientPort << "\n";
            }
            else
            {
                std::cout << "[SERVER]   -> FAILED to send to player " << playerId 
                          << " (" << client->playerName << ") - Error: " << strerror(errno) << "\n";
            }
        }
        else
        {
            std::cout << "[SERVER]   -> WARNING: Player " << playerId << " not found in clients map!\n";
        }
    }
    
    std::cout << "[SERVER] broadcastRoomUpdate: Successfully sent to " << sentCount 
              << "/" << room.playerIds.size() << " players\n";
}
void Server::broadcastItemUsed(const NetItemUsedPacket& pkt, const ClientKey& senderKey)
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
    
    // Añadir timestamp del servidor (si el cliente no lo proporcionó)
    if (payload->clientTimestamp == 0) {
        payload->clientTimestamp = ::GetCurrentTimeMillis();
    }
    
    // Reenviar a TODOS los clientes EXCEPTO el que envió
    int sentCount = 0;
    for (auto& entry : clients)
    {
        // No reenviar al que lo envió
        if (entry.first.ip == senderKey.ip && entry.first.port == senderKey.port)
            continue;
        
        int bytesSent = sendto(
            socketFd,
            buffer,
            sizeof(buffer),
            0,
            (sockaddr*)&entry.second.addr,
            sizeof(entry.second.addr)
        );
        
        if (bytesSent > 0)
        {
            sentCount++;
            std::cout << "[SERVER] Relayed item used from player " << pkt.playerId 
                      << " to player " << entry.second.state.playerId << "\n";
        }
    }
    
    std::cout << "[SERVER] broadcastItemUsed: Item ID " << pkt.itemId 
              << " relayed to " << sentCount << " other players\n";
}

void Server::broadcastProjectileState(const NetProjectileStatePacket& pkt, const ClientKey& senderKey)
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
    
    // Añadir timestamp del servidor a cada proyectil
    uint64_t serverTimestamp = GetCurrentTimeMillis();
    for (uint32_t i = 0; i < payload->projectileCount; ++i) {
        payload->projectiles[i].serverTimestamp = serverTimestamp;
    }
    
    // Reenviar a TODOS los clientes EXCEPTO el que envió
    int sentCount = 0;
    for (auto& entry : clients)
    {
        // No reenviar al que lo envió
        if (entry.first.ip == senderKey.ip && entry.first.port == senderKey.port)
            continue;
        
        int bytesSent = sendto(
            socketFd,
            buffer,
            sizeof(buffer),
            0,
            (sockaddr*)&entry.second.addr,
            sizeof(entry.second.addr)
        );
        
        if (bytesSent > 0)
            sentCount++;
    }
    
    std::cout << "[SERVER] broadcastProjectileState: " << pkt.projectileCount 
              << " projectiles relayed to " << sentCount << " other players\n";
}

void Server::broadcastProjectileHit(const NetProjectileHitPacket& pkt, const ClientKey& senderKey)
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
    
    // Reenviar a TODOS los clientes EXCEPTO el que envió
    int sentCount = 0;
    for (auto& entry : clients)
    {
        // No reenviar al que lo envió
        if (entry.first.ip == senderKey.ip && entry.first.port == senderKey.port)
            continue;
        
        int bytesSent = sendto(
            socketFd,
            buffer,
            sizeof(buffer),
            0,
            (sockaddr*)&entry.second.addr,
            sizeof(entry.second.addr)
        );
        
        if (bytesSent > 0)
            sentCount++;
    }
    
    std::cout << "[SERVER] broadcastProjectileHit: projectile " << pkt.projectileId 
              << " hit relayed to " << sentCount << " other players\n";
}

// =======================
// Funciones de manejo de carrera simplificadas
// =======================
void Server::handleRaceFinished(const NetRaceFinishedPacket& pkt, const ClientKey& senderKey)
{
    auto* client = findClientByPlayerId(pkt.playerId);
    if (!client)
    {
        std::cout << "[SERVER] ERROR: Player " << pkt.playerId << " not found for race finished\n";
        return;
    }
    
    // Validar que el ID del paquete coincida con el cliente
    if (pkt.playerId != client->state.playerId)
    {
        std::cout << "[SERVER] WARNING: RaceFinished ID mismatch! Packet claims " 
                  << pkt.playerId << " but client has " << client->state.playerId 
                  << ". Ignoring packet.\n";
        return;
    }
    
    // Verificar que el jugador esté en una sala
    if (client->roomId == 0)
    {
        std::cout << "[SERVER] Player " << pkt.playerId << " is not in a room, ignoring race finished\n";
        return;
    }
    
    // Marcar al jugador como terminado
    client->hasFinished = true;
    client->finishTime = pkt.finishTime;
    
    std::cout << "[SERVER] Player " << pkt.playerId << " (" << client->playerName 
              << ") finished race in " << pkt.finishTime << " ms with " 
              << pkt.totalLaps << " laps\n";
    
    // Iniciar timeout de carrera si es el primer jugador en terminar
    auto roomIt = rooms.find(client->roomId);
    if (roomIt != rooms.end())
    {
        const auto& room = roomIt->second;
        int finishedCount = 0;
        
        for (uint32_t playerId : room.playerIds)
        {
            auto* otherClient = findClientByPlayerId(playerId);
            if (otherClient && otherClient->hasFinished)
            {
                finishedCount++;
            }
        }
        
        // Si es el primer jugador en terminar, iniciar timeout
        if (finishedCount == 1 && !raceTimeoutActive)
        {
            raceTimeoutActive = true;
            raceTimeoutStart = getCurrentTime();
            std::cout << "[SERVER] First player finished. Starting " << raceTimeoutDuration 
                      << " second race timeout.\n";
            
            // Enviar countdown inicial a todos los jugadores en la sala
            broadcastRaceCountdown(client->roomId, raceTimeoutDuration, true);
        }
        else if (raceTimeoutActive)
        {
            // Si ya hay un timeout activo, enviar actualización del tiempo restante
            double elapsed = getCurrentTime() - raceTimeoutStart;
            float remaining = std::max(0.0f, static_cast<float>(raceTimeoutDuration - elapsed));
            broadcastRaceCountdown(client->roomId, remaining, true);
        }
    }
    
    // Calcular y enviar resultados finales
    NetFinalResultsPacket tempResults;
    calculateFinalResults(client->roomId, tempResults);
}

void Server::calculateFinalResults(uint32_t roomId, NetFinalResultsPacket& results)
{
    auto roomIt = rooms.find(roomId);
    if (roomIt == rooms.end())
    {
        std::cout << "[SERVER] ERROR: Room " << roomId << " not found for final results\n";
        return;
    }
    
    const auto& room = roomIt->second;
    
    // Recolectar todos los jugadores en la sala
    std::vector<std::tuple<uint32_t, uint64_t, bool>> allPlayers; // (playerId, finishTime, didFinish)
    
    for (uint32_t playerId : room.playerIds)
    {
        auto* client = findClientByPlayerId(playerId);
        if (client)
        {
            bool didFinish = client->hasFinished;
            uint64_t finishTime = didFinish ? client->finishTime : UINT64_MAX; // DNF al final
            allPlayers.emplace_back(playerId, finishTime, didFinish);
        }
    }
    
    // Ordenar: primero los que terminaron (por tiempo), luego los DNF
    std::sort(allPlayers.begin(), allPlayers.end(),
              [](const auto& a, const auto& b) { 
                  // Si ambos terminaron, ordenar por tiempo
                  if (std::get<2>(a) && std::get<2>(b))
                      return std::get<1>(a) < std::get<1>(b);
                  // Si solo uno terminó, el que terminó va primero
                  if (std::get<2>(a) && !std::get<2>(b))
                      return true;
                  if (!std::get<2>(a) && std::get<2>(b))
                      return false;
                  // Ambos DNF, mantener orden original
                  return false;
              });
    
    // Llenar estructura de resultados
    results.playerCount = 0;
    results.allPlayersFinished = true; // Asumir que todos terminaron inicialmente
    
    for (size_t i = 0; i < allPlayers.size() && i < MAX_PLAYERS; i++)
    {
        uint32_t playerId = std::get<0>(allPlayers[i]);
        uint64_t finishTime = std::get<1>(allPlayers[i]);
        bool didFinish = std::get<2>(allPlayers[i]);
        
        auto* client = findClientByPlayerId(playerId);
        if (client)
        {
            NetFinalResultsEntry& entry = results.results[results.playerCount++];
            entry.playerId = playerId;
            entry.position = static_cast<uint32_t>(i + 1); // 1-based position
            entry.finishTime = didFinish ? finishTime : 0; // 0 para DNF
            entry.didFinish = didFinish;
            strncpy(entry.playerName, client->playerName, sizeof(entry.playerName) - 1);
            entry.playerName[sizeof(entry.playerName) - 1] = '\0';
            
            // Actualizar posición de llegada en el cliente
            client->finishPosition = entry.position;
            
            // Si algún jugador no terminó, marcar que no todos terminaron
            if (!didFinish)
            {
                results.allPlayersFinished = false;
            }
        }
    }
    
    std::cout << "[SERVER] Final results for room " << roomId << ": " 
              << results.playerCount << " players, allFinished=" 
              << (results.allPlayersFinished ? "Yes" : "No") << "\n";
    
    // Enviar resultados a todos los jugadores en la sala
    broadcastFinalResults(roomId);
}

void Server::broadcastFinalResults(uint32_t roomId)
{
    auto roomIt = rooms.find(roomId);
    if (roomIt == rooms.end())
    {
        std::cout << "[SERVER] ERROR: Room " << roomId << " not found for broadcast final results\n";
        return;
    }
    
    const auto& room = roomIt->second;
    
    // Calcular resultados
    NetFinalResultsPacket results;
    calculateFinalResults(roomId, results);
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetFinalResultsPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_FINAL_RESULTS;
    header->length = sizeof(NetFinalResultsPacket);
    header->sessionToken = 0;
    
    // Payload
    NetFinalResultsPacket* payload = reinterpret_cast<NetFinalResultsPacket*>(buffer + sizeof(NetHeader));
    *payload = results;
    
    // Enviar a todos los jugadores en la sala
    int sentCount = 0;
    for (uint32_t playerId : room.playerIds)
    {
        auto* client = findClientByPlayerId(playerId);
        if (client)
        {
            int bytesSent = sendto(
                socketFd,
                buffer,
                sizeof(buffer),
                0,
                (sockaddr*)&client->addr,
                sizeof(client->addr)
            );
            
            if (bytesSent > 0)
            {
                sentCount++;
                std::cout << "[SERVER] Sent final results to player " << playerId 
                          << " (" << client->playerName << ")\n";
            }
        }
    }
    
    std::cout << "[SERVER] Final results broadcast to " << sentCount 
              << "/" << room.playerIds.size() << " players in room " << roomId << "\n";
}

// =======================
// Forzar fin de carrera por timeout
// =======================
void Server::forceRaceEndForAllRooms()
{
    std::cout << "[SERVER] ========== FORCING RACE END FOR ALL ROOMS ==========\n";
    
    for (auto& [roomId, room] : rooms)
    {
        if (!room.isInGame)
            continue;
            
        std::cout << "[SERVER] Forcing race end for room " << roomId 
                  << " with " << room.playerIds.size() << " players\n";
        
        // Marcar a todos los jugadores no terminados como DNF
        uint64_t currentTime = GetCurrentTimeMillis();
        int dnfCount = 0;
        
        for (uint32_t playerId : room.playerIds)
        {
            auto* client = findClientByPlayerId(playerId);
            if (client && !client->hasFinished)
            {
                // Marcar como DNF (Did Not Finish)
                client->hasFinished = true;
                client->finishTime = currentTime; // Usar tiempo actual como "tiempo de llegada"
                dnfCount++;
                
                std::cout << "[SERVER]   Player " << playerId << " (" << client->playerName 
                          << ") marked as DNF\n";
            }
        }
        
        std::cout << "[SERVER]   " << dnfCount << " players marked as DNF in room " << roomId << "\n";
        
        // Enviar resultados finales actualizados
        broadcastFinalResults(roomId);
        
        // Marcar la sala como no en juego
        room.isInGame = false;
    }
    
    // Marcar la carrera como terminada globalmente
    raceStarted = false;
    raceTimeoutActive = false;
    
    std::cout << "[SERVER] ========== RACE END FORCED FOR ALL ROOMS ==========\n";
}

// =======================
// Broadcast de countdown de carrera
// =======================
void Server::broadcastRaceCountdown(uint32_t roomId, float countdownSeconds, bool isActive)
{
    auto roomIt = rooms.find(roomId);
    if (roomIt == rooms.end())
    {
        std::cout << "[SERVER] ERROR: Room " << roomId << " not found for broadcast race countdown\n";
        return;
    }
    
    const auto& room = roomIt->second;
    
    // Crear buffer con header + payload
    alignas(64) char buffer[sizeof(NetHeader) + sizeof(NetRaceCountdownPacket)];
    
    // Header
    NetHeader* header = reinterpret_cast<NetHeader*>(buffer);
    header->magic = NET_MAGIC;
    header->version = NET_VERSION;
    header->type = PKT_RACE_COUNTDOWN;
    header->length = sizeof(NetRaceCountdownPacket);
    header->sessionToken = 0;
    
    // Payload
    NetRaceCountdownPacket* payload = reinterpret_cast<NetRaceCountdownPacket*>(buffer + sizeof(NetHeader));
    payload->roomId = roomId;
    payload->countdownSeconds = countdownSeconds;
    payload->isActive = isActive;
    
    std::cout << "[SERVER] Broadcasting race countdown for room " << roomId 
              << ": " << countdownSeconds << " seconds, active=" << (isActive ? "Yes" : "No") << "\n";
    
    // Enviar a todos los jugadores en la sala
    int sentCount = 0;
    for (uint32_t playerId : room.playerIds)
    {
        auto* client = findClientByPlayerId(playerId);
        if (client)
        {
            int bytesSent = sendto(
                socketFd,
                buffer,
                sizeof(buffer),
                0,
                (sockaddr*)&client->addr,
                sizeof(client->addr)
            );
            
            if (bytesSent > 0)
            {
                sentCount++;
                std::cout << "[SERVER]   -> Sent race countdown to player " << playerId 
                          << " (" << client->playerName << ")\n";
            }
        }
    }
    
    std::cout << "[SERVER] Race countdown broadcast to " << sentCount 
              << "/" << room.playerIds.size() << " players in room " << roomId << "\n";
}
