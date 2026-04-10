#pragma once

// === Platform Detection ===
#if defined(_WIN32) || defined(_WIN64)
    #ifndef PLATFORM_WINDOWS
        #define PLATFORM_WINDOWS
    #endif
#elif defined(__linux__)
    #define PLATFORM_LINUX
#elif defined(__APPLE__)
    #define PLATFORM_MACOS
#endif

// === Platform-specific includes ===
#ifdef PLATFORM_WINDOWS
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef NOGDI
        #define NOGDI
    #endif
    #ifndef NOUSER
        #define NOUSER
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
    #ifdef _MSC_VER
        #pragma comment(lib, "ws2_32.lib")
    #endif
#else
    #include <unistd.h>
    #include <arpa/inet.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <time.h>
    #include <fcntl.h>
    #include <errno.h>
#endif

#include <cstring>

namespace Platform {

// === Frame Pacing Defaults ===
#ifdef PLATFORM_WINDOWS
    inline int DefaultTargetFps() {
        return 120;
    }
#else
    inline int DefaultTargetFps() {
        return 60;
    }
#endif

// === Timing Functions ===
#ifdef PLATFORM_WINDOWS
    inline double GetTime() {
        static LARGE_INTEGER frequency;
        static bool initialized = false;
        
        if (!initialized) {
            QueryPerformanceFrequency(&frequency);
            initialized = true;
        }
        
        LARGE_INTEGER counter;
        QueryPerformanceCounter(&counter);
        return static_cast<double>(counter.QuadPart) / static_cast<double>(frequency.QuadPart);
    }
#else
    inline double GetTime() {
        timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return ts.tv_sec + ts.tv_nsec / 1e9;
    }
#endif

// === Socket Functions ===
#ifdef PLATFORM_WINDOWS
    using SocketHandle = SOCKET;
    constexpr SocketHandle INVALID_SOCKET_HANDLE = INVALID_SOCKET;
    
    inline bool InitializeNetworking() {
        WSADATA wsaData;
        return WSAStartup(MAKEWORD(2, 2), &wsaData) == 0;
    }
    
    inline void CleanupNetworking() {
        WSACleanup();
    }
    
    inline void CloseSocket(SocketHandle sock) {
        closesocket(sock);
    }
    
    inline int GetLastSocketError() {
        return WSAGetLastError();
    }
    
    inline bool WouldBlock() {
        return WSAGetLastError() == WSAEWOULDBLOCK;
    }
    
    // Hacer que el socket sea no bloqueante
    inline bool SetNonBlocking(SocketHandle sock) {
        u_long mode = 1;
        return ioctlsocket(sock, FIONBIO, &mode) == 0;
    }
    
#else
    using SocketHandle = int;
    constexpr SocketHandle INVALID_SOCKET_HANDLE = -1;
    
    inline bool InitializeNetworking() {
        return true; // No se requiere inicialización en Unix
    }
    
    inline void CleanupNetworking() {
        // No se requiere limpieza en Unix
    }
    
    inline void CloseSocket(SocketHandle sock) {
        close(sock);
    }
    
    inline int GetLastSocketError() {
        return errno;
    }
    
    inline bool WouldBlock() {
        return errno == EWOULDBLOCK || errno == EAGAIN;
    }
    
    // Hacer que el socket sea no bloqueante
    inline bool SetNonBlocking(SocketHandle sock) {
        int flags = fcntl(sock, F_GETFL, 0);
        return fcntl(sock, F_SETFL, flags | O_NONBLOCK) != -1;
    }
#endif

// === Sleep Functions ===
#ifdef PLATFORM_WINDOWS
    inline void SleepMs(int milliseconds) {
        Sleep(milliseconds);
    }
#else
    inline void SleepMs(int milliseconds) {
        usleep(milliseconds * 1000);
    }
#endif

} // namespace Platform
