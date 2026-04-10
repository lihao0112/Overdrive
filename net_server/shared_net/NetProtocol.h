#pragma once
#include <cstdint>
#include <ctime>

constexpr uint32_t MAX_PLAYERS = 8;
constexpr uint32_t MAX_ROOMS = 32;
constexpr uint32_t MAX_PLAYERS_PER_ROOM = 4;
constexpr uint32_t MAX_ROOM_NAME_LENGTH = 32;

// =======================
// HEADER DEL PROTOCOLO
// =======================
constexpr uint32_t NET_MAGIC = 0x4F445256; // "ODRV" en ASCII

struct NetHeader
{
    uint32_t magic;         // NET_MAGIC
    uint16_t version;       // Versión del protocolo (1)
    uint16_t type;          // Tipo de paquete (ver enum abajo)
    uint32_t length;        // Longitud del payload (sin incluir header)
    uint64_t sessionToken;  // Token de sesión (0 para handshake)
};

// Tipos de paquetes
enum NetPacketType : uint16_t
{
    PKT_HELLO = 1,          // Cliente → Servidor: Solicitud de conexión
    PKT_WELCOME = 2,        // Servidor → Cliente: Respuesta con ID y token
    PKT_ACK_WELCOME = 3,    // Cliente → Servidor: Confirmación de token
    PKT_HEARTBEAT = 4,      // Cliente → Servidor: Keep-alive
    PKT_PLAYER_UPDATE = 5,  // Cliente → Servidor: Actualización de estado
    PKT_STATE = 6,          // Servidor → Cliente: Estado del juego
    PKT_LOBBY_UPDATE = 7,   // Servidor → Cliente: Estado del lobby
    PKT_ROOM_LIST = 8,      // Servidor → Cliente: Lista de salas
    PKT_ROOM_UPDATE = 9,    // Servidor → Cliente: Actualización de sala
    PKT_CREATE_ROOM = 10,   // Cliente → Servidor: Crear sala
    PKT_JOIN_ROOM = 11,     // Cliente → Servidor: Unirse a sala
    PKT_LEAVE_ROOM = 12,    // Cliente → Servidor: Salir de sala
    PKT_KICK_PLAYER = 13,   // Cliente → Servidor: Expulsar jugador
    PKT_START_GAME = 14,    // Cliente → Servidor: Iniciar juego
    PKT_PLAYER_READY = 15,  // Cliente → Servidor: Estado de listo
    PKT_LOBBY_JOIN = 16,    // Cliente → Servidor: Unirse al lobby
    PKT_BOT_UPDATE = 17,    // Cliente → Servidor: Actualización de bots
    PKT_START_RACE = 18,    // Host → Servidor → Clientes: Iniciar carrera
    PKT_PLAYER_HELLO = 19,  // Cliente → Servidor: Hello con persistentId
    PKT_ITEM_USED = 20,     // Cliente → Servidor → Clientes: Item utilizado
    PKT_PROJECTILE_STATE = 21,  // Servidor → Clientes: Estado de proyectiles
    PKT_PROJECTILE_HIT = 22,    // Cliente → Servidor → Clientes: Proyectil impactó
    PKT_RACE_FINISHED = 23, // Cliente → Servidor: Terminó la carrera
    PKT_FINAL_RESULTS = 24, // Servidor → Clientes: Resultados finales
    PKT_RACE_COUNTDOWN = 25, // Servidor → Clientes: Countdown de fin de carrera
};

constexpr uint16_t NET_VERSION = 1;

// =======================
// Cliente → Servidor
// =======================
struct NetInputPacket
{
    uint32_t playerId;

    bool forward;
    bool backward;
    bool left;
    bool right;
    bool brake;
};

// =======================
// Servidor → Cliente
// =======================
struct NetPlayerState
{
    uint32_t playerId;

    float px, py, pz;   // posición
    float vx, vy, vz;   // velocidad
    float rotation;
};

struct NetBotState {
    uint32_t botId;
    float px, py, pz;
    float vx, vy, vz;
    float rotation;
};


constexpr uint32_t MAX_BOTS = 16;

struct NetStatePacket
{
    uint32_t playerCount;
    NetPlayerState players[MAX_PLAYERS];

    uint32_t botCount;
    NetBotState bots[MAX_BOTS];
};


// =======================
// Bienvenida (asignar ID)
// =======================
struct NetWelcomePacket
{
    uint32_t playerId;
};


struct NetVec3
{
    float x;
    float y;
    float z;
};

// Función para enviar la posición de salida a cada jugador en función de su Id.
// Usa la misma lógica que en singleplayer: grid 2D con 2 jugadores por fila
inline NetVec3 GetSpawnPosition(uint32_t playerId)
{
    // Misma configuración que en singleplayer (GameScene.cpp)
    const float baseZ = 100.0f;       // Posición Z base (jugador principal)
    const float spacingZ = 8.0f;      // Distancia entre filas (hacia adelante)
    const int playersPerRow = 2;      // 2 jugadores por fila (2 carriles)
    
    // Asegurar que playerId sea al menos 1
    uint32_t adjustedId = (playerId == 0) ? 1 : playerId;
    
    // Calcular fila y columna (0-based)
    // NOTA: En singleplayer, el jugador está en la última fila (row 0)
    // Los bots se colocan hacia adelante (z creciente)
    uint32_t row = (adjustedId - 1) / playersPerRow;
    uint32_t col = (adjustedId - 1) % playersPerRow;
    
    // Posiciones: 
    // - col 0 = carril izquierdo (-3.5) 
    // - col 1 = carril derecho (3.5) - posición del jugador en singleplayer
    float posX = (col == 0) ? -3.5f : 3.5f;
    
    // En singleplayer: jugador en baseZ, bots hacia adelante (z creciente)
    // Para multijugador: todos los jugadores hacia adelante desde la posición base
    float posZ = baseZ + (row * spacingZ);
    
    return {
        posX,
        0.0f,
        posZ
    };
}

// =======================
// Host → Servidor (estado de bots)
// =======================
struct NetBotUpdatePacket
{
    uint32_t botCount;
    NetBotState bots[MAX_BOTS];
};

// =======================
// Cliente → Servidor (estado jugador)
// =======================
struct NetPlayerUpdatePacket
{
    uint32_t playerId;

    float px, py, pz;
    float vx, vy, vz;
    float rotation;
};

// =======================
// Información de jugador en sala
// =======================
struct NetRoomPlayerInfo
{
    uint32_t playerId;
    char playerName[32]; // Nombre del jugador
    bool isHost;         // ¿Es el host de la sala?
    bool isReady;        // ¿Está listo para jugar?
};

// =======================
// Información de sala
// =======================
struct NetRoomInfo
{
    uint32_t roomId;
    char roomName[MAX_ROOM_NAME_LENGTH];
    uint32_t playerCount;
    uint32_t maxPlayers;
    bool isPrivate;      // ¿Sala privada?
    bool isInGame;       // ¿Ya está en juego?
    uint32_t mapSeed;    // Seed para generación determinista del mapa
    uint32_t mapId;      // ID del mapa seleccionado (0-8)
    uint32_t raceLapCount; // Vueltas configuradas para la carrera
    NetRoomPlayerInfo players[MAX_PLAYERS_PER_ROOM];
};

// =======================
// Lista de salas disponibles
// =======================
struct NetRoomListPacket
{
    uint32_t roomCount;
    NetRoomInfo rooms[MAX_ROOMS];
};

// =======================
// Actualización de sala específica
// =======================
struct NetRoomUpdatePacket
{
    NetRoomInfo roomInfo;
};

// =======================
// Comandos de sala
// =======================
struct NetCreateRoomPacket
{
    char roomName[MAX_ROOM_NAME_LENGTH];
    uint32_t maxPlayers;
    bool isPrivate;
    char password[32];   // Contraseña si es privada
};

struct NetJoinRoomPacket
{
    uint32_t roomId;
    char password[32];   // Contraseña si es privada
};

struct NetLeaveRoomPacket
{
    uint32_t playerId;
};

struct NetKickPlayerPacket
{
    uint32_t targetPlayerId; // Jugador a expulsar
};

struct NetStartGamePacket
{
    uint32_t roomId;
    uint32_t raceLapCount; // Vueltas seleccionadas por el host
    uint32_t mapSeed;      // Seed generada por el host
    uint32_t mapId;        // ID del mapa seleccionado (0-8)
};

struct NetPlayerReadyPacket
{
    uint32_t playerId;
    bool isReady;
};

// =======================
// Paquetes de Lobby (para compatibilidad)
// =======================
struct NetLobbyPlayerInfo
{
    uint32_t playerId;
    char playerName[32]; // Nombre del jugador
};

struct NetLobbyUpdatePacket
{
    uint32_t playerCount;
    NetLobbyPlayerInfo players[MAX_PLAYERS];
    float countdownTimer; // Temporizador gestionado por servidor
    bool raceStarted;     // ¿Ha empezado la carrera?
};

struct NetLobbyJoinPacket
{
    char playerName[32]; // Nombre del jugador al unirse
};

// =======================
// Hello con persistentId
// =======================
struct NetPlayerHelloPacket
{
    uint32_t persistentId;  // ID persistente del cliente (desde Preferences)
    char playerName[32];    // Nombre del jugador
};

struct NetStartRacePacket
{
    bool start; // Comando para empezar la carrera
};

// =======================
// Items y Proyectiles
// =======================
struct NetItemUsedPacket
{
    uint32_t playerId;          // ID del jugador que usó el item
    uint32_t itemId;            // ID del item
    uint8_t itemType;           // Tipo de item (0=SELF_BUFF, 1=ATTACK, 2=ENEMY_DEBUFF)
    float posX, posY, posZ;     // Posición del jugador
    float dirX, dirY, dirZ;     // Dirección del ataque (si aplica)
    uint32_t projectileEntityId; // ID de la entidad del proyectil (si es atacante)
    uint64_t clientTimestamp;   // Tiempo del cliente en milisegundos
};

constexpr uint32_t MAX_PROJECTILES = 32;

struct NetProjectileState
{
    uint32_t projectileId;      // ID de la entidad del proyectil
    uint32_t shooterId;         // ID del jugador que lanzó
    uint32_t itemId;            // ID del item
    uint8_t itemType;           // Tipo de item
    float px, py, pz;           // Posición
    float vx, vy, vz;           // Velocidad
    bool isActive;              // ¿Está activo?
    uint64_t serverTimestamp;   // Tiempo del servidor en milisegundos
};

struct NetProjectileStatePacket
{
    uint32_t projectileCount;
    NetProjectileState projectiles[MAX_PROJECTILES];
};

struct NetProjectileHitPacket
{
    uint32_t projectileId;      // ID único del proyectil (del contador)
    uint32_t shooterId;         // ID del jugador que lanzó
    uint32_t targetId;          // ID del jugador impactado
    uint32_t itemId;            // ID del item
    uint8_t itemType;           // Tipo de item
    float hitX, hitY, hitZ;     // Posición del impacto
    uint64_t serverTimestamp;   // Tiempo del servidor en milisegundos
};

// =======================
// Carrera simplificada
// =======================
struct NetRaceFinishedPacket
{
    uint32_t playerId;          // ID del jugador que terminó
    uint64_t finishTime;        // Tiempo de finalización en ms (desde el inicio de la carrera)
    uint32_t totalLaps;         // Vueltas totales completadas
};

struct NetFinalResultsEntry
{
    uint32_t playerId;          // ID del jugador
    uint32_t position;          // Posición final (1-based)
    uint64_t finishTime;        // Tiempo de finalización en ms (0 si no terminó)
    char playerName[32];        // Nombre del jugador
    bool didFinish;             // ¿Terminó la carrera? (false = DNF - Did Not Finish)
};

struct NetFinalResultsPacket
{
    uint32_t playerCount;                       // Número de jugadores que terminaron
    NetFinalResultsEntry results[MAX_PLAYERS];  // Resultados finales
    bool allPlayersFinished;                    // ¿Todos los jugadores terminaron?
};

// =======================
// Countdown de fin de carrera
// =======================
struct NetRaceCountdownPacket
{
    uint32_t roomId;           // ID de la sala
    float countdownSeconds;    // Tiempo restante en segundos
    bool isActive;             // ¿Está activo el countdown?
};

// Función de utilidad para obtener tiempo actual en milisegundos
inline uint64_t GetCurrentTimeMillis() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + (uint64_t)ts.tv_nsec / 1000000;
}

