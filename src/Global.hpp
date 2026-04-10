#pragma once

#include "FilesSystem/FilesManager.hpp"
#include <random>
#include <string>

struct Preferences
{
    struct Player
    {
        int id;
        std::string name;
    };
    Player player;
    int lobbyId{};
    int lobbyMaxPlayerCount{};
    std::string lobbyName{};
    bool isHost{};
    void Save()
    {
        internal_playerData->Set("id", player.id);
        internal_playerData->Set("name", player.name);
        internal_playerData->Set("lobbyId", lobbyId);
        internal_playerData->Set("host", isHost);
        internal_playerDataFile.Save();
    }
    FileObject *GetPlayerData() { return internal_playerData; }

    File internal_playerDataFile;
    FileObject *internal_playerData;

    int GenerateId()
    {
        static std::random_device rd;  // seed
        static std::mt19937 gen(rd()); // Mersenne Twister
        static std::uniform_int_distribution<int> dist(100000000, 999999999);
        // 9-digit positive int (safe range)

        return dist(gen);
    }
};

// loader function
bool LoadPreferences(Preferences &preferences, const std::string &filename);