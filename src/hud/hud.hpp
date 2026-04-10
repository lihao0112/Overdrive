#pragma once

#include <string>
#include <cstdint>
#include <vector>
#include "../Types/Vector3D.hpp"


struct HudElement {
    std::string text;
    int posX;
    int posY;
    int fontSize;
    unsigned int color;
};

struct HudRectangle {
    int posX;
    int posY;
    int width;
    int height;
    unsigned int color;
    bool outline;
};


class HUD {
public:
    
    HUD() = default;
    
    
    std::vector<HudElement> calculateAll(int position, int totalPlayers, 
                                         int currentLap, int totalLaps,
                                         float raceTime, int coins,
                                         float speed, const std::string& currentItem,
                                         int screenWidth, int screenHeight);
    
    
    HudElement calculatePosition(int position, int totalPlayers, int screenWidth);
    
    
    HudElement calculateLap(int currentLap, int totalLaps, int screenWidth);
    HudElement calculateCheckpointProgress(int screenWidth);
    
    
    HudElement calculateTime(float raceTime, int screenWidth);
    
   
    HudElement calculateCoins(int coins, int screenWidth);
    
    
    HudElement calculateSpeed(float speed, int screenHeight);
    
   
    HudElement calculateItem(const std::string& currentItem, int screenWidth, int screenHeight);
    
    
    std::vector<std::tuple<int, int, int, int, unsigned int>> calculateBackgrounds(int screenWidth);

    std::vector<HudRectangle> calculateVictoryBackgrounds(int screenWidth, int screenHeight);
    std::vector<HudElement> calculateVictoryMenu(int screenWidth, int screenHeight, int selectedOption, float finalRaceTime);
    void calculateMiniMap(const std::vector<Vector3D>& waypointPositions,
                          const std::vector<Vector3D>& checkpointPositions,
                          const Vector3D* playerPos,
                          const std::vector<Vector3D>& otherCarPositions,
                          int screenWidth,
                          int screenHeight,
                          std::vector<HudRectangle>& outRects,
                          std::vector<HudElement>& outTexts);

    // Conteo de vueltas
    // Llama en update con la posición del jugador y las posiciones de waypoints en orden.
    // Devuelve true si se completó una vuelta nueva.
    bool updateLapProgress(const Vector3D& playerPos,
                           const std::vector<Vector3D>& checkpointPositions,
                           const Vector3D& finishPosition,
                           int& currentLap, int totalLaps);
    void resetLaps();

    // Cuenta atrás de inicio
    std::vector<HudElement> calculateCountdown(const std::string& countdownText, int screenWidth, int screenHeight);
    std::vector<HudElement> calculateReverseWarning(bool showWarning, int screenWidth);
    std::vector<HudElement> calculateRaceEndCountdown(bool isActive, bool raceFinished, float countdownRemaining, int screenWidth);

    // Verificar si se ha completado una vuelta válida (pasando por todos los checkpoints)
    bool hasCompletedValidLap() const;

private:
   
    std::string formatTime(float seconds) const;
    
    
    std::string formatSpeed(float speed) const;
    
    
    int measureText(const std::string& text, int fontSize) const;
    
    // Colores para los elementos del HUD (formato 0xRRGGBBAA)
    static constexpr unsigned int COLOR_POSITION = 0xFF0000FF;     // Rojo
    static constexpr unsigned int COLOR_LAP = 0x0000FFFF;         // Azul  
    static constexpr unsigned int COLOR_TIME = 0x00AA00FF;        // Verde
    static constexpr unsigned int COLOR_COINS = 0xFFAA00FF;       // Naranja
    static constexpr unsigned int COLOR_SPEED = 0x888888FF;       // Gris
    static constexpr unsigned int COLOR_ITEM = 0xAA00AAFF;        // Púrpura
    static constexpr unsigned int COLOR_BACKGROUND = 0x00000080;  // Negro semi-transparente
    
    // Tamaños de fuente
    static constexpr int FONT_SIZE_LARGE = 40;    // Para posición
    static constexpr int FONT_SIZE_MEDIUM = 30;   // Para vuelta y objeto
    static constexpr int FONT_SIZE_SMALL = 24;    // Para tiempo, monedas y velocidad

    // Zona rectangular de detección (mitad del tamaño en cada eje XZ)
    // Valores ajustados: mucho más pequeño para mayor precisión en la zona de meta
    static constexpr float LAP_ZONE_HALF_X = 15.f;   // ancho total: 30 unidades (muy preciso)
    static constexpr float LAP_ZONE_HALF_Z = 20.f;   // largo total: 40 unidades (muy preciso)

    // Estado de conteo de vueltas
    int   lapNextWaypoint{0};  // próximo waypoint que el jugador debe alcanzar
    bool  lapHasLeftStart{false}; // true una vez que el jugador supera el primer waypoint
    bool  lapSequenceInitialized{false};
    int   lapPassedCheckpoints{0};
    int   lapTotalCheckpoints{0};
};
