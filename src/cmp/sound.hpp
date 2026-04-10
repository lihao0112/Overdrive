#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include "../Types/Vector3D.hpp"

namespace CMP {

// Estados básicos de reproducción de sonido
enum class SoundState {
    Inactive,
    Play,
    Playing,
    Pause,
    Paused,
    Resume,
    Stop,
    Stopped
};

struct listener {
    Vector3D position{0.0f, 0.0f, 0.0f};
    Vector3D forward{0.0f, 0.0f, 1.0f};
    Vector3D up{0.0f, 1.0f, 0.0f};
    Vector3D velocity{0.0f, 0.0f, 0.0f};
};

struct sound {
    
    std::string sound_id{};

    // Propiedades generales
    float volume{1.0f};
    float pitch{1.0f};
    bool loop{false};
    bool is3d{false};
    bool playOnStart{false};

    // Parámetros dinámicos (nombre -> valor)
    std::unordered_map<std::string, float> parameters{};

    // Estado de reproducción
    SoundState state{SoundState::Inactive};

    // Flags para evitar llamadas redundantes
    bool dirtyVolume{false};
    bool dirtyPitch{false};
    bool dirtyParameters{false};
    bool dirtyTransform{false};
};

} // namespace CMP
