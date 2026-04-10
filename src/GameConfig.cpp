#include "GameConfig.hpp"
#include <fstream>
#include <iostream>
#include <filesystem>

GameMode GameConfig::mode = GameMode::Singleplayer;
bool GameConfig::isHost = false;
int GameConfig::raceCarCount = 8;
int GameConfig::raceLapCount = 3;

// Configuración de red con valores por defecto
std::string GameConfig::serverIP = GameConfig::DEFAULT_SERVER_IP;
int GameConfig::serverPort = GameConfig::DEFAULT_SERVER_PORT;

// Seed para generación de mapa procedural (0 = aleatorio)
uint32_t GameConfig::mapSeed = 0;

// ID del mapa seleccionado (0 = Small_1 por defecto)
int GameConfig::mapId = 0;

// Función para cargar configuración del servidor desde archivo
void GameConfig::LoadServerConfig()
{
    std::string configPath = "Saves/System/server_config.txt";
    
    // Crear directorio si no existe
    std::filesystem::create_directories("Saves/System");
    
    std::ifstream file(configPath);
    if (!file.is_open())
    {
        std::cout << "[GameConfig] No server config file found, using defaults: "
                  << DEFAULT_SERVER_IP << ":" << DEFAULT_SERVER_PORT << std::endl;
        return;
    }
    
    std::string line;
    while (std::getline(file, line))
    {
        if (line.find("IP=") == 0)
        {
            serverIP = line.substr(3);
            // Si la IP está vacía, usar el valor por defecto
            if (serverIP.empty())
            {
                serverIP = DEFAULT_SERVER_IP;
                std::cout << "[GameConfig] Empty IP in config, using default: " << DEFAULT_SERVER_IP << std::endl;
            }
            else
            {
                std::cout << "[GameConfig] Loaded server IP: " << serverIP << std::endl;
            }
        }
        else if (line.find("PORT=") == 0)
        {
            try
            {
                serverPort = std::stoi(line.substr(5));
                std::cout << "[GameConfig] Loaded server port: " << serverPort << std::endl;
            }
            catch (...)
            {
                std::cout << "[GameConfig] Invalid port in config, using default: " << DEFAULT_SERVER_PORT << std::endl;
                serverPort = DEFAULT_SERVER_PORT;
            }
        }
    }
    
    file.close();
}

// Función para guardar configuración del servidor en archivo
void GameConfig::SaveServerConfig()
{
    std::string configPath = "Saves/System/server_config.txt";
    
    // Crear directorio si no existe
    std::filesystem::create_directories("Saves/System");
    
    std::ofstream file(configPath);
    if (!file.is_open())
    {
        std::cout << "[GameConfig] ERROR: Could not save server config to " << configPath << std::endl;
        return;
    }
    
    file << "IP=" << serverIP << "\n";
    file << "PORT=" << serverPort << "\n";
    
    file.close();
    std::cout << "[GameConfig] Server config saved: " << serverIP << ":" << serverPort << std::endl;
}

// Función para probar conexión (placeholder - se implementará en NetworkManager)
bool GameConfig::TestServerConnection()
{
    std::cout << "[GameConfig] Testing connection to " << serverIP << ":" << serverPort << std::endl;
    // Esta función debería ser implementada en NetworkManager
    // Por ahora solo devuelve true para permitir continuar
    return true;
}
