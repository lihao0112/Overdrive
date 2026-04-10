#pragma once
#include "../../utils/PlatformUtils.hpp"
#include "MessageCodes.hpp"
#include "MessagePacket.hpp"
#include <cstring>
#include <stdexcept>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

class API
{
  public:
    static bool Init(Platform::SocketHandle *socket, sockaddr_in *address)
    {
        addr = nullptr;
        socketFd = nullptr;
        if (socket == nullptr || *socket == Platform::INVALID_SOCKET_HANDLE)
            return false;

        socketFd = socket;
        addr = address;
        return true;
    }

    // SEND: code + string content
    static bool Send(int code, const std::string &content)
    {
        if (socketFd == nullptr || addr == nullptr)
            return false;

        MessagePacket packet{};

        std::string final = std::to_string(code) + "|" + content;

        strncpy(packet.data, final.c_str(), sizeof(packet.data) - 1);
        packet.data[sizeof(packet.data) - 1] = '\0';

        int sent = sendto(*socketFd, reinterpret_cast<const char *>(&packet), sizeof(packet), 0,
                  reinterpret_cast<const sockaddr *>(addr), sizeof(*addr));

        return sent == sizeof(packet);
    }
    struct ReceivedMessage
    {
        std::vector<std::string> variables;
        int GetCode()
        {
            if (variables.size() > 0)
            {
                return std::stoi(variables[0]);
            }
            return -1;
        }

        template <typename T> T Get(int index) const
        {
            if (index < 0 || index >= variables.size())
                throw std::out_of_range("Index out of range");

            const std::string &value = variables[index];

            if constexpr (std::is_same_v<T, int>)
            {
                return std::stoi(value);
            }
            else if constexpr (std::is_same_v<T, float>)
            {
                return std::stof(value);
            }
            else if constexpr (std::is_same_v<T, bool>)
            {
                return value == "1" || value == "true";
            }
            else
            {
                return value;
            }
        }
    };

    // RECEIVE: returns list of strings
    static std::vector<ReceivedMessage> Receive()
    {
        std::vector<ReceivedMessage> allPackets{};

        if (socketFd == nullptr)
            return allPackets;

        while (true)
        {
            MessagePacket packet{};
            sockaddr_in from{};
            socklen_t len = sizeof(from);

            int received = recvfrom(*socketFd, reinterpret_cast<char *>(&packet), sizeof(packet), 0, (sockaddr *) &from, &len);

            if (received <= 0)
                break;

            packet.data[sizeof(packet.data) - 1] = '\0';

            std::string content = packet.data;

            ReceivedMessage parsed{};
            std::string current;

            for (char c : content)
            {
                if (c == '|')
                {
                    parsed.variables.push_back(current);
                    current.clear();
                }
                else
                {
                    current += c;
                }
            }

            if (!current.empty())
                parsed.variables.push_back(current);

            allPackets.push_back(parsed);
        }

        return allPackets;
    }

  private:
    static Platform::SocketHandle *socketFd;
    static sockaddr_in *addr;
};