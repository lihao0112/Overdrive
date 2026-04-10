#pragma once

#include <string>

namespace AUDIO {
    struct AudioVec3;
}

// Forward declarations para evitar incluir headers de FMOD en el header.
struct FMOD_SYSTEM;
struct FMOD_SOUND;
struct FMOD_CHANNEL;

class FmodSound {
private:
    FMOD_SYSTEM* system_{nullptr};
    FMOD_SOUND* sound_{nullptr};
    FMOD_CHANNEL* channel_{nullptr};
    float currentVolume{1.0f};
    bool isCurrentlyPlaying{false};

public:
    FmodSound(const std::string& filePath, void* system);
    ~FmodSound();

    // API simple para pruebas (NO es ISound)
    void play();
    void stop();
    void pause();
    void resume();

    void setVolume(float volume);
    float getVolume() const;

    void set3DAttributes(const AUDIO::AudioVec3& position, const AUDIO::AudioVec3& velocity);
    void setPitch(float pitch);
    void setLooping(bool loop);

    bool isPlaying() const;
    float getDuration() const;
    float getCurrentTime() const;
};
