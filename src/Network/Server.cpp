#include "Server.h"
#include "../utils/PlatformUtils.hpp"
#include <cstring>

bool Server::Start(int port)
{
    socketFd = socket(AF_INET, SOCK_DGRAM, 0);
    if (socketFd == Platform::INVALID_SOCKET_HANDLE)
        return false;
    
    // Hacer el socket no bloqueante
    Platform::SetNonBlocking(socketFd);

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    API::Init(&socketFd, &serverAddr);

    return bind(socketFd,
                (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == 0;
}

void Server::Update()
{
    NetInputPacket input{};
    sockaddr_in clientAddr{};
    socklen_t addrLen = sizeof(clientAddr);

    int received = recvfrom(socketFd,
                            reinterpret_cast<char*>(&input),
                            sizeof(input),
                            0,  // No flags, socket ya es no bloqueante
                            (sockaddr*)&clientAddr,
                            &addrLen);

    if (received <= 0)
        return;

    // Estado del jugador local (estructura SIMPLE)
    auto& player = players[input.playerId];

    // Movimiento simple
    if (input.forward)  player.z += 0.1f;
    if (input.backward) player.z -= 0.1f;
    if (input.left)     player.x -= 0.1f;
    if (input.right)    player.x += 0.1f;

    // Paquete de estado hacia el cliente
    NetPlayerState state{};
    state.playerId = input.playerId;

    state.px = player.x;
    state.py = 0.f;
    state.pz = player.z;

    state.vx = 0.f;
    state.vy = 0.f;
    state.vz = 0.f;

    state.rotation = 0.f;


    sendto(socketFd,
            reinterpret_cast<const char*>(&state),
           sizeof(state),
           0,
           (sockaddr*)&clientAddr,
           addrLen);
}


