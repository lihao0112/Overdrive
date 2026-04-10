#pragma once
#include <string>
#include <cstdint>

enum class GameMode {
    Singleplayer,
    Multiplayer
};

struct GameConfig {
    static GameMode mode;
    static bool isHost;
    
    // Configuración de red
    static std::string serverIP;
    static int serverPort;
    
    // Valores por defecto
    static constexpr const char* DEFAULT_SERVER_IP = "127.0.0.1";
    static constexpr int DEFAULT_SERVER_PORT = 7777;
    // Valores esperados: 4 u 8.
    static int raceCarCount;
    // Valores esperados: 1 a 5.
    static int raceLapCount;
    
    // Seed para generación de mapa procedural
    static uint32_t mapSeed;
    
    // ID del mapa seleccionado (0-8)
    static int mapId;
    
    // Funciones de configuración de servidor
    static void LoadServerConfig();
    static void SaveServerConfig();
    static bool TestServerConnection();
};
