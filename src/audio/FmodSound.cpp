#include "ISound.hpp"
#include "FmodSound.hpp"
#include <iostream>
#include <memory>

#include <fmod.h>
#include <fmod_errors.h>

#ifndef NDEBUG
#define FMOD_DEBUG_LOG(msg) do { std::cout << msg << std::endl; } while (false)
#else
#define FMOD_DEBUG_LOG(msg) do { } while (false)
#endif

FmodSound::FmodSound(const std::string& filePath, void* system) {
    system_ = static_cast<FMOD_SYSTEM*>(system);
    FMOD_RESULT result = FMOD_System_CreateSound(system_, filePath.c_str(), FMOD_DEFAULT, nullptr, &sound_);
    if (result != FMOD_OK) {
        std::cerr << "Error loading sound: " << FMOD_ErrorString(result) << std::endl;
    }
    FMOD_DEBUG_LOG("[FMOD] Sound loaded: " << filePath);
}

FmodSound::~FmodSound() {
    stop();
    if (sound_) {
        FMOD_Sound_Release(sound_);
    }
}

void FmodSound::play() {
    if (!system_ || !sound_) {
        return;
    }

    FMOD_RESULT result = FMOD_System_PlaySound(system_, sound_, nullptr, false, &channel_);
    if (result != FMOD_OK) {
        std::cerr << "[FMOD] playSound failed: " << FMOD_ErrorString(result) << std::endl;
        return;
    }
    if (channel_) {
        FMOD_Channel_SetVolume(channel_, currentVolume);
    }
    isCurrentlyPlaying = true;
    FMOD_DEBUG_LOG("[FMOD] Playing sound");
}

void FmodSound::stop() {
    if (channel_) {
        FMOD_Channel_Stop(channel_);
        channel_ = nullptr;
    }
    isCurrentlyPlaying = false;
    FMOD_DEBUG_LOG("[FMOD] Stopped sound");
}

void FmodSound::pause() {
    if (channel_) {
        FMOD_Channel_SetPaused(channel_, true);
        FMOD_DEBUG_LOG("[FMOD] Paused sound");
    }
}

void FmodSound::resume() {
    if (channel_) {
        FMOD_Channel_SetPaused(channel_, false);
        FMOD_DEBUG_LOG("[FMOD] Resumed sound");
    }
}

void FmodSound::setVolume(float volume) {
    currentVolume = volume;
    if (channel_) {
        FMOD_Channel_SetVolume(channel_, volume);
        FMOD_DEBUG_LOG("[FMOD] Volume set to " << volume);
    }
}

float FmodSound::getVolume() const {
    return currentVolume;
}

void FmodSound::set3DAttributes(const AUDIO::AudioVec3& position, const AUDIO::AudioVec3& velocity) {
    if (!channel_) {
        return;
    }
    FMOD_VECTOR pos{position.x, position.y, position.z};
    FMOD_VECTOR vel{velocity.x, velocity.y, velocity.z};
    FMOD_Channel_Set3DAttributes(channel_, &pos, &vel);
}

void FmodSound::setPitch(float pitch) {
    if (!channel_) {
        return;
    }
    FMOD_Channel_SetPitch(channel_, pitch);
}

void FmodSound::setLooping(bool loop) {
    if (!sound_) {
        return;
    }
    FMOD_Sound_SetMode(sound_, loop ? FMOD_LOOP_NORMAL : FMOD_LOOP_OFF);
}

bool FmodSound::isPlaying() const {
    return isCurrentlyPlaying;
}

float FmodSound::getDuration() const {
    if (sound_) {
        unsigned int length = 0;
        FMOD_Sound_GetLength(sound_, &length, FMOD_TIMEUNIT_MS);
        return static_cast<float>(length) / 1000.0f;
    }
    return 0.0f;
}

float FmodSound::getCurrentTime() const {
    return 0.0f;  // Implementar si es necesario
}