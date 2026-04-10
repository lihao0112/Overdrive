#include "hud.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <limits>
#include <tuple>

namespace
{
constexpr int kHudTopMargin = 16;
constexpr int kRightColumnGap = 12;
constexpr int kRightColumnShift = 130;
constexpr int kRightInfoExtraShift = 28;
constexpr int kRightPositionY = 64;
constexpr int kRightLapY = 128;
constexpr int kRightCheckpointY = 164;
constexpr int kMiniMapY = 192;

struct OrdinalParts
{
    std::string number;
    std::string suffix;
};

OrdinalParts splitOrdinal(int position)
{
    int absPos = std::abs(position);
    int lastTwo = absPos % 100;
    std::string suffix = "th";

    if (lastTwo < 11 || lastTwo > 13)
    {
        switch (absPos % 10)
        {
            case 1:
                suffix = "st";
                break;
            case 2:
                suffix = "nd";
                break;
            case 3:
                suffix = "rd";
                break;
            default:
                break;
        }
    }

    return OrdinalParts{std::to_string(position), suffix};
}
}

std::vector<HudElement> HUD::calculateAll(int position, int totalPlayers, 
                                         int currentLap, int totalLaps,
                                         float raceTime, int coins,
                                         float speed, const std::string& currentItem,
                                         int screenWidth, int screenHeight) {
    std::vector<HudElement> elements;
    OrdinalParts ordinal = splitOrdinal(position);
    
    // Calcular cada elemento
    HudElement positionNumber = calculatePosition(position, totalPlayers, screenWidth);
    elements.push_back(positionNumber);

    const int suffixFontSize = FONT_SIZE_MEDIUM;
    const int suffixSpacing = (ordinal.number == "1" && ordinal.suffix == "st") ? 0 : 5;
    int suffixX = positionNumber.posX + measureText(positionNumber.text, positionNumber.fontSize) + suffixSpacing;
    int suffixY = positionNumber.posY + std::max(0, (positionNumber.fontSize - suffixFontSize) / 2 + 2);
    elements.push_back(HudElement{ordinal.suffix, suffixX, suffixY, suffixFontSize, COLOR_POSITION});

    elements.push_back(calculateLap(currentLap, totalLaps, screenWidth));
    elements.push_back(calculateCheckpointProgress(screenWidth));
    elements.push_back(calculateTime(raceTime, screenWidth));
    elements.push_back(HudElement{formatTime(raceTime), 20, kHudTopMargin + FONT_SIZE_SMALL + 4, FONT_SIZE_SMALL, COLOR_TIME});
    elements.push_back(calculateCoins(coins, screenWidth));
    elements.push_back(calculateSpeed(speed, screenHeight));
    elements.push_back(calculateItem(currentItem, screenWidth, screenHeight));
    
    return elements;
}

HudElement HUD::calculatePosition(int position, int totalPlayers, int screenWidth) {
    (void)totalPlayers;
    OrdinalParts ordinal = splitOrdinal(position);

    // Columna derecha superior: posicion -> vuelta -> checkpoint -> minimapa.
    const int minimapW = 320;  // Más ancho: 320 píxeles (antes 280)
    const int minimapMargin = 16;
    const int spacingToMiniMap = kRightColumnGap;
    const int minimapX = screenWidth - minimapW - minimapMargin;
    const int numberFontSize = FONT_SIZE_LARGE + 10;

    int textWidth = measureText(ordinal.number, numberFontSize);
    int x = minimapX - textWidth - spacingToMiniMap + kRightColumnShift;
    x = std::max(20, x);
    int y = kRightPositionY;
    
    return HudElement{ordinal.number, x, y, numberFontSize, COLOR_POSITION};
}

HudElement HUD::calculateLap(int currentLap, int totalLaps, int screenWidth) {
    std::string text = std::to_string(currentLap) + "/" + std::to_string(totalLaps);

    const int minimapW = 320;  // Más ancho: 320 píxeles (antes 280)
    const int minimapMargin = 16;
    const int minimapX = screenWidth - minimapW - minimapMargin;
    
    // Se alinea con la columna derecha, a la izquierda del minimapa.
    int textWidth = measureText(text, FONT_SIZE_MEDIUM);
    int x = std::max(20, minimapX - textWidth - kRightColumnGap + kRightColumnShift + kRightInfoExtraShift);
    
    return HudElement{text, x, kRightLapY, FONT_SIZE_MEDIUM, COLOR_LAP};
}

HudElement HUD::calculateCheckpointProgress(int screenWidth) {
    std::string text = "CP: " + std::to_string(lapPassedCheckpoints) + "/" + std::to_string(lapTotalCheckpoints);

    int textWidth = measureText(text, FONT_SIZE_SMALL);
    const int minimapW = 320;  // Más ancho: 320 píxeles (antes 280)
    const int minimapMargin = 16;
    const int minimapX = screenWidth - minimapW - minimapMargin;
    int x = std::max(20, minimapX - textWidth - kRightColumnGap + kRightColumnShift + kRightInfoExtraShift);

    return HudElement{text, x, kRightCheckpointY, FONT_SIZE_SMALL, COLOR_TIME};
}

HudElement HUD::calculateTime(float raceTime, int screenWidth) {
    (void)raceTime;
    std::string text = "TIME";
    (void)screenWidth;
    int x = 20;
    int y = kHudTopMargin;
    
    return HudElement{text, x, y, FONT_SIZE_SMALL, COLOR_TIME};
}

HudElement HUD::calculateCoins(int coins, int screenWidth) {
    std::string text = "COINS: " + std::to_string(coins);
    (void)screenWidth;
    int x = 260;
    int y = kHudTopMargin;
    
    return HudElement{text, x, y, FONT_SIZE_SMALL, COLOR_COINS};
}

HudElement HUD::calculateSpeed(float speed, int screenHeight) {
    std::string text = "VEL: " + formatSpeed(speed);
    int y = screenHeight - 40; // 40 píxeles desde abajo
    
    return HudElement{text, 20, y, FONT_SIZE_SMALL, COLOR_SPEED};
}

HudElement HUD::calculateItem(const std::string& currentItem, int screenWidth, int screenHeight) {
    std::string text = "ITEM: " + currentItem;
    
    int textWidth = measureText(text, FONT_SIZE_MEDIUM);
    int x = screenWidth - textWidth - 20; // 20 píxeles de margen
    int y = screenHeight - 40; // 40 píxeles desde abajo
    
    return HudElement{text, x, y, FONT_SIZE_MEDIUM, COLOR_ITEM};
}

std::vector<std::tuple<int, int, int, int, unsigned int>> HUD::calculateBackgrounds(int screenWidth) {
    (void)screenWidth;
    std::vector<std::tuple<int, int, int, int, unsigned int>> backgrounds;
    
    return backgrounds;
}

std::vector<HudRectangle> HUD::calculateVictoryBackgrounds(int screenWidth, int screenHeight)
{
    std::vector<HudRectangle> rects;

    int panelWidth = 520;
    int panelHeight = 220;
    int panelX = (screenWidth - panelWidth) / 2;
    int panelY = (screenHeight - panelHeight) / 2;

    rects.push_back(HudRectangle{0, 0, screenWidth, screenHeight, 0x000000B0, false});
    rects.push_back(HudRectangle{panelX, panelY, panelWidth, panelHeight, 0x202020F0, false});
    rects.push_back(HudRectangle{panelX, panelY, panelWidth, panelHeight, 0xFFFFFFFF, true});

    return rects;
}

std::vector<HudElement> HUD::calculateVictoryMenu(int screenWidth, int screenHeight, int selectedOption, float finalRaceTime)
{
    std::vector<HudElement> elements;

    int panelWidth = 520;
    int panelHeight = 260;
    int panelX = (screenWidth - panelWidth) / 2;
    int panelY = (screenHeight - panelHeight) / 2;

    const std::string title = "Finished!";
    const int titleSize = 42;
    const int titleX = panelX + (panelWidth - measureText(title, titleSize)) / 2;
    elements.push_back(HudElement{title, titleX, panelY + 28, titleSize, 0xFFD700FF});

    const std::string finalTimeText = "TOTAL TIME: " + formatTime(finalRaceTime);
    const int finalTimeSize = 24;
    const int finalTimeX = panelX + (panelWidth - measureText(finalTimeText, finalTimeSize)) / 2;
    elements.push_back(HudElement{finalTimeText, finalTimeX, panelY + 86, finalTimeSize, 0x00E430FF});

    const std::string menuText = "BACK TO MENU";
    const int optionSize = 28;
    const int menuX = panelX + (panelWidth - measureText(menuText, optionSize)) / 2;
    elements.push_back(HudElement{menuText, menuX, panelY + 160, optionSize, 0x00E430FF});

    const std::string helpText = "PRESS ENTER";
    const int helpSize = 20;
    const int helpX = panelX + (panelWidth - measureText(helpText, helpSize)) / 2;
    elements.push_back(HudElement{helpText, helpX, panelY + 222, helpSize, 0xC8C8C8FF});

    return elements;
}

void HUD::calculateMiniMap(const std::vector<Vector3D>& waypointPositions,
                          const std::vector<Vector3D>& checkpointPositions,
                          const Vector3D* playerPos,
                          const std::vector<Vector3D>& otherCarPositions,
                          int screenWidth,
                          int screenHeight,
                          std::vector<HudRectangle>& outRects,
                          std::vector<HudElement>& outTexts)
{
    outRects.clear();
    outTexts.clear();

    // Minimapa aún más ancho
    const int minimapW = 320;  // 40 píxeles más ancho (antes 280), total 100 píxeles más que el original
    const int minimapH = 220;  // Mantenemos la altura
    const int minimapMargin = 16;
    const int minimapX = screenWidth - minimapW - minimapMargin;
    const int minimapY = kMiniMapY;
    const int innerPad = 16;  // Un poco más de padding interno

    // Sin fondo ni borde - minimapa limpio y transparente

    if (waypointPositions.empty())
        return;

    float minX = std::numeric_limits<float>::max();
    float maxX = std::numeric_limits<float>::lowest();
    float minZ = std::numeric_limits<float>::max();
    float maxZ = std::numeric_limits<float>::lowest();

    for (const auto &wp : waypointPositions)
    {
        minX = std::min(minX, wp.x_);
        maxX = std::max(maxX, wp.x_);
        minZ = std::min(minZ, wp.z_);
        maxZ = std::max(maxZ, wp.z_);
    }

    float spanX = std::max(maxX - minX, 1.0f);
    float spanZ = std::max(maxZ - minZ, 1.0f);
    int mapLeft = minimapX + innerPad;
    int mapTop = minimapY + innerPad;
    int mapW = minimapW - (innerPad * 2);
    int mapH = minimapH - (innerPad * 2);

    auto projectToMiniMap = [&](const Vector3D &p, int &outX, int &outY)
    {
        float nx = (p.x_ - minX) / spanX;
        float nz = (p.z_ - minZ) / spanZ;
        nx = std::clamp(nx, 0.0f, 1.0f);
        nz = std::clamp(nz, 0.0f, 1.0f);

        outX = mapLeft + static_cast<int>((1.0f - nx) * static_cast<float>(mapW));
        outY = mapTop + static_cast<int>(nz * static_cast<float>(mapH));
    };

    // Dibujar líneas que conecten los waypoints (solo las rectas del circuito)
    if (waypointPositions.size() > 1)
    {
        std::vector<std::pair<int, int>> projectedPoints;
        projectedPoints.reserve(waypointPositions.size());
        
        // Primero proyectar todos los puntos
        for (const auto &wp : waypointPositions)
        {
            int px = 0, py = 0;
            projectToMiniMap(wp, px, py);
            projectedPoints.emplace_back(px, py);
        }
        
        // Dibujar líneas entre puntos consecutivos (rectas más anchas)
        for (size_t i = 0; i < projectedPoints.size(); ++i)
        {
            size_t next = (i + 1) % projectedPoints.size(); // Conectar el último con el primero
            const auto& [x1, y1] = projectedPoints[i];
            const auto& [x2, y2] = projectedPoints[next];
            
            float dx = static_cast<float>(x2 - x1);
            float dy = static_cast<float>(y2 - y1);
            float length = std::sqrt(dx * dx + dy * dy);
            
            if (length > 0.0f)
            {
                float stepX = dx / length;
                float stepY = dy / length;
                
                // Dibujar segmentos más anchos (línea de 4 píxeles de ancho)
                for (float t = 0.0f; t <= length; t += 0.8f)
                {
                    int segX = static_cast<int>(x1 + stepX * t);
                    int segY = static_cast<int>(y1 + stepY * t);
                    // Línea más ancha gris (4x4 píxeles)
                    outRects.push_back(HudRectangle{segX - 1, segY - 1, 4, 4, 0x808080FF, false});
                }
            }
        }
        
        // NO dibujar los puntos de waypoint - solo las líneas
    }

    // Checkpoints (puntos MÁS GRANDES - 13x13 píxeles)
    for (const auto &cp : checkpointPositions)
    {
        int cpX = 0, cpY = 0;
        projectToMiniMap(cp, cpX, cpY);
        // Checkpoint más grande: cuadrado magenta de 13x13 píxeles (antes 9x9)
        outRects.push_back(HudRectangle{cpX - 6, cpY - 4, 9, 9, 0xFF00FFFF, false});
    }

    // Línea de salida/llegada (punto MÁS GRANDE - 13x13 píxeles, igual que los checkpoints)
    int startX = 0, startY = 0;
    projectToMiniMap(waypointPositions.back(), startX, startY);
    // Punto amarillo más grande para la línea de salida/llegada (13x13 píxeles)
    outRects.push_back(HudRectangle{startX - 6, startY - 4, 9, 9, 0xFFFF00FF, false});

    // Otros coches (puntos rojos más grandes) - se dibujan PRIMERO
    for (const auto &carPos : otherCarPositions)
    {
        int botX = 0, botY = 0;
        projectToMiniMap(carPos, botX, botY);
        // Punto rojo más grande para otros coches
        outRects.push_back(HudRectangle{botX - 4, botY - 4, 9, 9, 0xFF0000FF, false});
    }

    // Jugador (punto verde más grande) - se dibuja ÚLTIMO para que esté por encima
    if (playerPos)
    {
        int playerX = 0, playerY = 0;
        projectToMiniMap(*playerPos, playerX, playerY);
        // Punto verde más grande para el jugador
        outRects.push_back(HudRectangle{playerX - 4, playerY - 4, 9, 9, 0x00FF00FF, false});
    }
}

std::string HUD::formatTime(float seconds) const {
    int minutes = static_cast<int>(seconds) / 60;
    int secs = static_cast<int>(seconds) % 60;
    int milliseconds = static_cast<int>((seconds - static_cast<int>(seconds)) * 100);
    
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << minutes << ":"
        << std::setfill('0') << std::setw(2) << secs << "."
        << std::setfill('0') << std::setw(2) << milliseconds;
    
    return oss.str();
}

std::string HUD::formatSpeed(float speed) const {
    // Convertir velocidad a km/h (asumiendo que 1 unidad = 1 m/s, *3.6 para km/h)
    float kmh = speed * 3.6f;
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(0) << kmh << " km/h";
    
    return oss.str();
}

int HUD::measureText(const std::string& text, int fontSize) const {
    // Estimación simple del ancho del texto
    // En una implementación real, esto debería usar la fachada para medir el texto
    // Por ahora, usamos una estimación aproximada: ~0.6 * fontSize por carácter
    return static_cast<int>(static_cast<double>(text.length()) * fontSize * 0.6);
}

void HUD::resetLaps()
{
    lapNextWaypoint = 0;
    lapHasLeftStart = false;
    lapSequenceInitialized = false;
    lapPassedCheckpoints = 0;
    lapTotalCheckpoints = 0;
}

// Función auxiliar para verificar si un punto está dentro de un rectángulo rotado
static bool isPointInRotatedRect(const Vector3D& point, const Vector3D& rectCenter, 
                                 float halfWidth, float halfLength, float angleRad)
{
    // Calcular vector desde el centro del rectángulo al punto
    float dx = point.x_ - rectCenter.x_;
    float dz = point.z_ - rectCenter.z_;
    
    // Rotar el punto al sistema de coordenadas local del rectángulo
    float cosA = std::cos(angleRad);
    float sinA = std::sin(angleRad);
    
    // Rotación inversa (del mundo al local del rectángulo)
    float localX = dx * cosA + dz * sinA;
    float localZ = -dx * sinA + dz * cosA;
    
    // Verificar si está dentro del rectángulo alineado con ejes locales
    return (std::abs(localX) < halfWidth) && (std::abs(localZ) < halfLength);
}

// Función alternativa: detección circular (más simple, funciona mejor en curvas)
static bool isPointInCircularZone(const Vector3D& point, const Vector3D& center, float radius)
{
    float dx = point.x_ - center.x_;
    float dz = point.z_ - center.z_;
    float distanceSquared = dx * dx + dz * dz;
    return distanceSquared < (radius * radius);
}

// Función para calcular el ángulo de dirección entre dos puntos
static float calculateDirectionAngle(const Vector3D& from, const Vector3D& to)
{
    float dx = to.x_ - from.x_;
    float dz = to.z_ - from.z_;
    
    // Calcular ángulo en radianes (0 apunta hacia +Z, π/2 hacia +X)
    return std::atan2(dx, dz);
}

bool HUD::updateLapProgress(const Vector3D& playerPos,
                             const std::vector<Vector3D>& checkpointPositions,
                             const Vector3D& finishPosition,
                             int& currentLap, int totalLaps)
{
    lapTotalCheckpoints = static_cast<int>(checkpointPositions.size());

    if (!lapSequenceInitialized)
    {
        lapNextWaypoint = 0;
        lapHasLeftStart = false;
        lapPassedCheckpoints = 0;
        lapSequenceInitialized = true;
    }

    if (lapNextWaypoint < lapTotalCheckpoints)
    {
        const Vector3D& checkpointTarget = checkpointPositions[lapNextWaypoint];
        
        // Calcular dirección del camino en este checkpoint
        // Usar una dirección suave que tenga en cuenta tanto el segmento anterior como el siguiente
        float angleRad = 0.0f;
        
        if (lapTotalCheckpoints > 1)
        {
            if (lapNextWaypoint > 0 && lapNextWaypoint + 1 < lapTotalCheckpoints)
            {
                // Checkpoint intermedio: usar promedio de dirección entre segmento anterior y siguiente
                float anglePrev = calculateDirectionAngle(checkpointPositions[lapNextWaypoint - 1], checkpointTarget);
                float angleNext = calculateDirectionAngle(checkpointTarget, checkpointPositions[lapNextWaypoint + 1]);
                
                // Promedio angular (teniendo en cuenta la circularidad de los ángulos)
                // Usar atan2 del promedio de los vectores unitarios
                float cosPrev = std::cos(anglePrev);
                float sinPrev = std::sin(anglePrev);
                float cosNext = std::cos(angleNext);
                float sinNext = std::sin(angleNext);
                
                float avgCos = (cosPrev + cosNext) * 0.5f;
                float avgSin = (sinPrev + sinNext) * 0.5f;
                
                angleRad = std::atan2(avgSin, avgCos);
            }
            else if (lapNextWaypoint > 0)
            {
                // Último checkpoint: usar dirección desde el anterior
                angleRad = calculateDirectionAngle(checkpointPositions[lapNextWaypoint - 1], checkpointTarget);
            }
            else
            {
                // Primer checkpoint: usar dirección hacia el siguiente
                angleRad = calculateDirectionAngle(checkpointTarget, checkpointPositions[1]);
            }
        }
        // Si no hay dirección disponible, angleRad permanece 0 (rectángulo alineado con ejes)
        
        // Verificar si el jugador está dentro del rectángulo rotado
        bool inside = isPointInRotatedRect(playerPos, checkpointTarget, LAP_ZONE_HALF_X, LAP_ZONE_HALF_Z, angleRad);
        
        // Si no está dentro del rectángulo rotado, intentar con detección circular como fallback
        // Esto ayuda en curvas donde la alineación no es perfecta
        if (!inside)
        {
            // Usar un radio basado en las dimensiones del rectángulo (la diagonal)
            float radius = std::sqrt(LAP_ZONE_HALF_X * LAP_ZONE_HALF_X + LAP_ZONE_HALF_Z * LAP_ZONE_HALF_Z);
            inside = isPointInCircularZone(playerPos, checkpointTarget, radius);
        }
        
        if (inside)
        {
            lapNextWaypoint++;
            lapPassedCheckpoints = std::min(lapNextWaypoint, lapTotalCheckpoints);
            lapHasLeftStart = (lapPassedCheckpoints >= lapTotalCheckpoints);
        }

        return false;
    }

    // Para la línea de meta, también usar detección rotada si es posible
    // Calcular dirección de la línea de meta (usando el último checkpoint y la meta)
    float finishAngleRad = 0.0f;
    if (!checkpointPositions.empty())
    {
        finishAngleRad = calculateDirectionAngle(checkpointPositions.back(), finishPosition);
    }
    
    // Crear una posición desplazada para la meta (más hacia adelante en la dirección del camino)
    Vector3D shiftedFinishPosition = finishPosition;
    if (!checkpointPositions.empty())
    {
        // Calcular vector de dirección desde el último checkpoint hacia la meta
        Vector3D direction = finishPosition - checkpointPositions.back();
        // Normalizar el vector de dirección
        float length = std::sqrt(direction.x_ * direction.x_ + direction.z_ * direction.z_);
        if (length > 0.0f)
        {
            // Desplazar la posición de la meta 20 unidades hacia adelante en la dirección del camino
            float shiftAmount = 20.0f;
            shiftedFinishPosition.x_ += (direction.x_ / length) * shiftAmount;
            shiftedFinishPosition.z_ += (direction.z_ / length) * shiftAmount;
        }
    }
    
    if (isPointInRotatedRect(playerPos, shiftedFinishPosition, LAP_ZONE_HALF_X, LAP_ZONE_HALF_Z, finishAngleRad) && lapHasLeftStart)
    {
        if (lapPassedCheckpoints >= lapTotalCheckpoints && lapTotalCheckpoints > 0)
        {
            // Debug: imprimir información sobre la vuelta completada
            std::cout << "[HUD] ¡Vuelta completada! Vuelta actual: " << currentLap << std::endl;
            
            lapHasLeftStart = false;
            lapPassedCheckpoints = 0;
            lapNextWaypoint = 0;
            currentLap++;
            return true;
        }
    }

    return false;
}

std::vector<HudElement> HUD::calculateCountdown(const std::string& countdownText, int screenWidth, int screenHeight)
{
    std::vector<HudElement> elements;
    
    if (countdownText.empty())
        return elements;
    
    int countdownSize = 80;
    
    // Calcular posición centrada
    int textWidth = measureText(countdownText, countdownSize);
    int xPos = (screenWidth - textWidth) / 2;
    int yPos = (screenHeight - countdownSize) / 2;
    
    // Color según el número (rojo para 3, naranja para 2, amarillo para 1, verde para GO!)
    unsigned int color = 0xFFFFFFFF; // Blanco por defecto
    if (countdownText == "3") color = 0xFF0000FF; // Rojo
    else if (countdownText == "2") color = 0xFFA500FF; // Naranja
    else if (countdownText == "1") color = 0xFFFF00FF; // Amarillo
    else if (countdownText == "GO!") color = 0x00FF00FF; // Verde
    else if (countdownText == "READY") color = 0x808080FF; // Gris
    
    elements.push_back(HudElement{countdownText, xPos, yPos, countdownSize, color});
    
    return elements;
}

std::vector<HudElement> HUD::calculateReverseWarning(bool showWarning, int screenWidth)
{
    std::vector<HudElement> elements;
    if (!showWarning)
    {
        return elements;
    }

    const std::string reverseText = "Reverse!";
    const int reverseFontSize = 48;
    const int reverseX = (screenWidth - measureText(reverseText, reverseFontSize)) / 2;
    const int reverseY = 60;
    elements.push_back(HudElement{reverseText, reverseX, reverseY, reverseFontSize, 0xFF2020FF});
    return elements;
}

std::vector<HudElement> HUD::calculateRaceEndCountdown(bool isActive, bool raceFinished, float countdownRemaining, int screenWidth)
{
    std::vector<HudElement> elements;
    if (!isActive || raceFinished)
    {
        return elements;
    }

    const int secondsLeft = static_cast<int>(std::ceil(countdownRemaining));
    const std::string countdownText = "RACE ENDS ON " + std::to_string(std::max(0, secondsLeft)) + "s";
    const int countdownSize = 44;
    const int countdownX = (screenWidth - measureText(countdownText, countdownSize)) / 2;
    const int countdownY = 120;
    elements.push_back(HudElement{countdownText, countdownX, countdownY, countdownSize, 0xFF2020FF});
    return elements;
}

bool HUD::hasCompletedValidLap() const
{
    return lapPassedCheckpoints >= lapTotalCheckpoints && lapTotalCheckpoints > 0 && lapHasLeftStart;
}
