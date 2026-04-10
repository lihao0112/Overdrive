#include "FmodSoundEngine.hpp"

namespace AUDIO {

std::string FmodSoundEngine::resolveEventPath(const std::string& soundId) {
    return soundId;
}

FMOD_STUDIO_EVENTINSTANCE* FmodSoundEngine::getInstanceFromComponent(const CMP::sound*) {
    return nullptr;
}

FmodSoundEngine::FmodSoundEngine() = default;

FmodSoundEngine::~FmodSoundEngine() = default;

bool FmodSoundEngine::init(const std::string&) {
    isInitialized_ = true;
    return true;
}

bool FmodSoundEngine::loadBank(const std::string&) {
    return true;
}

bool FmodSoundEngine::loadSoundConfig(const std::string&) {
    return true;
}

void FmodSoundEngine::registerSound(const std::string&, const std::string&) {}

void FmodSoundEngine::shutdown() {
    isInitialized_ = false;
}

void FmodSoundEngine::update() {}

bool FmodSoundEngine::createSoundInstance(CMP::sound* soundComponent) {
    return soundComponent != nullptr;
}

void FmodSoundEngine::releaseSoundInstance(CMP::sound* soundComponent) {
    if (soundComponent) {
        soundComponent->state = CMP::SoundState::Inactive;
    }
}

void FmodSoundEngine::play(CMP::sound* soundComponent) {
    if (soundComponent) {
        soundComponent->state = CMP::SoundState::Playing;
    }
}

void FmodSoundEngine::stop(CMP::sound* soundComponent, bool) {
    if (soundComponent) {
        soundComponent->state = CMP::SoundState::Stopped;
    }
}

void FmodSoundEngine::pause(CMP::sound* soundComponent) {
    if (soundComponent) {
        soundComponent->state = CMP::SoundState::Paused;
    }
}

void FmodSoundEngine::resume(CMP::sound* soundComponent) {
    if (soundComponent) {
        soundComponent->state = CMP::SoundState::Playing;
    }
}

void FmodSoundEngine::setVolume(CMP::sound* soundComponent, float volume) {
    if (soundComponent) {
        soundComponent->volume = volume;
    }
}

float FmodSoundEngine::getVolume(const CMP::sound* soundComponent) const {
    return soundComponent ? soundComponent->volume : 0.0f;
}

void FmodSoundEngine::set3DAttributes(CMP::sound*, const AudioVec3&, const AudioVec3&) {}

void FmodSoundEngine::setPitch(CMP::sound* soundComponent, float pitch) {
    if (soundComponent) {
        soundComponent->pitch = pitch;
    }
}

void FmodSoundEngine::setLooping(CMP::sound* soundComponent, bool loop) {
    if (soundComponent) {
        soundComponent->loop = loop;
    }
}

bool FmodSoundEngine::isPlaying(const CMP::sound* soundComponent) const {
    return soundComponent && soundComponent->state == CMP::SoundState::Playing;
}

float FmodSoundEngine::getDuration(const CMP::sound*) const {
    return 0.0f;
}

float FmodSoundEngine::getCurrentTime(const CMP::sound*) const {
    return 0.0f;
}

void FmodSoundEngine::setListenerAttributes(int, const AudioVec3&, const AudioVec3&, const AudioVec3&, const AudioVec3&) {}

} // namespace AUDIO
