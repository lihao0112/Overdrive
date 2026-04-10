#pragma once
#include <unordered_map>
#include "../utils/PlatformUtils.hpp"
#include "API/API.hpp"
#include "shared_net/NetProtocol.h"
class Server
{
public:
    bool Start(int port);
    void Update();

private:
    Platform::SocketHandle socketFd{Platform::INVALID_SOCKET_HANDLE};
    sockaddr_in serverAddr{};

    struct PlayerData {
        float x{0}, y{0}, z{0};
    };

    std::unordered_map<int, PlayerData> players;
};
