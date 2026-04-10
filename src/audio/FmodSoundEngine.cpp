#include "FmodSoundEngine.hpp"

#include <fmod.h>
#include <fmod_errors.h>
#include <fmod_studio.h>

#include <fstream>
#include <iostream>
#include <vector>

#ifndef NDEBUG
#define FMOD_DEBUG_LOG(msg) do { std::cout << msg << std::endl; } while (false)
#else
#define FMOD_DEBUG_LOG(msg) do { } while (false)
#endif

namespace AUDIO {

std::string FmodSoundEngine::resolveEventPath(const std::string& soundId) {
    const auto it = soundRegistry_.find(soundId);
    if (it != soundRegistry_.end()) {
        return it->second;
    }
    std::cerr << "[FMOD] WARNING: sound_id '" << soundId << "' not registered, using as direct event path" << std::endl;
    return soundId;
}

FMOD_STUDIO_EVENTINSTANCE* FmodSoundEngine::getInstanceFromComponent(const CMP::sound* soundComponent) {
    if (!soundComponent) {
        return nullptr;
    }

    const auto it = instancePool_.find(soundComponent);
    return it != instancePool_.end() ? it->second : nullptr;
}

FmodSoundEngine::FmodSoundEngine() {
    init();
}

FmodSoundEngine::~FmodSoundEngine() {
    shutdown();
}

bool FmodSoundEngine::init(const std::string& banksPath) {
    if (isInitialized_) {
        return true;
    }

    FMOD_RESULT result = FMOD_Studio_System_Create(&studioSystem_, FMOD_VERSION);
    if (result != FMOD_OK) {
        std::cerr << "[FMOD] FMOD_Studio_System_Create failed: " << FMOD_ErrorString(result) << std::endl;
        return false;
    }

    result = FMOD_Studio_System_Initialize(studioSystem_, 512, FMOD_STUDIO_INIT_NORMAL, FMOD_INIT_NORMAL, nullptr);
    if (result != FMOD_OK) {
        std::cerr << "[FMOD] FMOD_Studio_System_Initialize failed: " << FMOD_ErrorString(result) << std::endl;
        FMOD_Studio_System_Release(studioSystem_);
        studioSystem_ = nullptr;
        return false;
    }

    result = FMOD_Studio_System_GetCoreSystem(studioSystem_, &coreSystem_);
    if (result != FMOD_OK) {
        std::cerr << "[FMOD] FMOD_Studio_System_GetCoreSystem failed: " << FMOD_ErrorString(result) << std::endl;
        shutdown();
        return false;
    }

    FMOD_System_Set3DSettings(coreSystem_, 1.0f, 1.0f, 1.0f);

    const std::string masterBankPath = banksPath + "/Master.bank";
    const std::string masterStringsBankPath = banksPath + "/Master.strings.bank";

    result = FMOD_Studio_System_LoadBankFile(studioSystem_, masterStringsBankPath.c_str(), FMOD_STUDIO_LOAD_BANK_NORMAL, &masterStringsBank_);
    if (result != FMOD_OK) {
        std::cerr << "[FMOD] Failed to load Master.strings.bank: " << FMOD_ErrorString(result) << std::endl;
        shutdown();
        return false;
    }

    result = FMOD_Studio_System_LoadBankFile(studioSystem_, masterBankPath.c_str(), FMOD_STUDIO_LOAD_BANK_NORMAL, &masterBank_);
    if (result != FMOD_OK) {
        std::cerr << "[FMOD] Failed to load Master.bank: " << FMOD_ErrorString(result) << std::endl;
        shutdown();
        return false;
    }

    FMOD_Studio_Bank_LoadSampleData(masterBank_);

    int eventCount = 0;
    FMOD_Studio_Bank_GetEventCount(masterBank_, &eventCount);
    if (eventCount > 0) {
        std::vector<FMOD_STUDIO_EVENTDESCRIPTION*> events(static_cast<size_t>(eventCount));
        int actualCount = 0;
        FMOD_Studio_Bank_GetEventList(masterBank_, events.data(), eventCount, &actualCount);

        for (int i = 0; i < actualCount; ++i) {
            char path[512] = {};
            FMOD_Studio_EventDescription_GetPath(events[static_cast<size_t>(i)], path, static_cast<int>(sizeof(path)), nullptr);
            FMOD_DEBUG_LOG("[FMOD] Event: " << path);
        }
    }

    isInitialized_ = true;
    loadSoundConfig(banksPath + "/../audio_config.json");
    return true;
}

void FmodSoundEngine::update() {
    if (studioSystem_) {
        FMOD_Studio_System_Update(studioSystem_);
    }
}

bool FmodSoundEngine::createSoundInstance(CMP::sound* soundComponent) {
    if (!soundComponent || !studioSystem_ || soundComponent->sound_id.empty()) {
        return false;
    }

    const std::string eventPath = resolveEventPath(soundComponent->sound_id);

    FMOD_STUDIO_EVENTDESCRIPTION* eventDesc = nullptr;
    const auto cacheIt = eventDescriptions_.find(eventPath);
    if (cacheIt != eventDescriptions_.end()) {
        eventDesc = cacheIt->second;
    } else {
        FMOD_RESULT result = FMOD_Studio_System_GetEvent(studioSystem_, eventPath.c_str(), &eventDesc);
        if (result != FMOD_OK) {
            std::cerr << "[FMOD] getEvent failed for " << eventPath << ": " << FMOD_ErrorString(result) << std::endl;
            return false;
        }
        eventDescriptions_[eventPath] = eventDesc;
    }

    FMOD_STUDIO_EVENTINSTANCE* instance = nullptr;
    FMOD_RESULT result = FMOD_Studio_EventDescription_CreateInstance(eventDesc, &instance);
    if (result != FMOD_OK) {
        std::cerr << "[FMOD] createInstance failed for " << eventPath << ": " << FMOD_ErrorString(result) << std::endl;
        return false;
    }

    instancePool_[soundComponent] = instance;
    return true;
}

void FmodSoundEngine::releaseSoundInstance(CMP::sound* soundComponent) {
    if (!soundComponent) {
        return;
    }

    const auto it = instancePool_.find(soundComponent);
    if (it != instancePool_.end() && it->second) {
        FMOD_Studio_EventInstance_Stop(it->second, FMOD_STUDIO_STOP_IMMEDIATE);
        FMOD_Studio_EventInstance_Release(it->second);
        instancePool_.erase(it);
    }

    soundComponent->state = CMP::SoundState::Inactive;
}

void FmodSoundEngine::play(CMP::sound* soundComponent) {
    if (!soundComponent) {
        return;
    }

    FMOD_STUDIO_EVENTINSTANCE* instance = getInstanceFromComponent(soundComponent);
    if (!instance) {
        return;
    }

    FMOD_Studio_EventInstance_SetVolume(instance, soundComponent->volume);
    FMOD_Studio_EventInstance_SetPitch(instance, soundComponent->pitch);
    for (const auto& param : soundComponent->parameters) {
        FMOD_Studio_EventInstance_SetParameterByName(instance, param.first.c_str(), param.second, false);
    }

    const FMOD_RESULT result = FMOD_Studio_EventInstance_Start(instance);
    if (result == FMOD_OK) {
        soundComponent->state = CMP::SoundState::Playing;
    }
}

void FmodSoundEngine::stop(CMP::sound* soundComponent, bool immediate) {
    if (!soundComponent) {
        return;
    }

    FMOD_STUDIO_EVENTINSTANCE* instance = getInstanceFromComponent(soundComponent);
    if (!instance) {
        return;
    }

    FMOD_Studio_EventInstance_Stop(instance, immediate ? FMOD_STUDIO_STOP_IMMEDIATE : FMOD_STUDIO_STOP_ALLOWFADEOUT);
    soundComponent->state = CMP::SoundState::Stopped;
}

void FmodSoundEngine::pause(CMP::sound* soundComponent) {
    if (!soundComponent) {
        return;
    }

    FMOD_STUDIO_EVENTINSTANCE* instance = getInstanceFromComponent(soundComponent);
    if (!instance) {
        return;
    }

    FMOD_Studio_EventInstance_SetPaused(instance, true);
    soundComponent->state = CMP::SoundState::Paused;
}

void FmodSoundEngine::resume(CMP::sound* soundComponent) {
    if (!soundComponent) {
        return;
    }

    FMOD_STUDIO_EVENTINSTANCE* instance = getInstanceFromComponent(soundComponent);
    if (!instance) {
        return;
    }

    FMOD_Studio_EventInstance_SetPaused(instance, false);
    soundComponent->state = CMP::SoundState::Playing;
}

void FmodSoundEngine::setVolume(CMP::sound* soundComponent, float volume) {
    if (!soundComponent) {
        return;
    }

    soundComponent->volume = volume;
    FMOD_STUDIO_EVENTINSTANCE* instance = getInstanceFromComponent(soundComponent);
    if (instance) {
        FMOD_Studio_EventInstance_SetVolume(instance, volume);
    }
}

float FmodSoundEngine::getVolume(const CMP::sound* soundComponent) const {
    if (!soundComponent) {
        return 0.0f;
    }

    FMOD_STUDIO_EVENTINSTANCE* instance = const_cast<FmodSoundEngine*>(this)->getInstanceFromComponent(soundComponent);
    if (!instance) {
        return soundComponent->volume;
    }

    float volume = 0.0f;
    FMOD_Studio_EventInstance_GetVolume(instance, &volume, nullptr);
    return volume;
}

void FmodSoundEngine::set3DAttributes(CMP::sound* soundComponent, const AudioVec3& position, const AudioVec3& velocity) {
    if (!soundComponent) {
        return;
    }

    FMOD_STUDIO_EVENTINSTANCE* instance = getInstanceFromComponent(soundComponent);
    if (!instance) {
        return;
    }

    FMOD_3D_ATTRIBUTES attributes{};
    attributes.position = {position.x, position.y, position.z};
    attributes.velocity = {velocity.x, velocity.y, velocity.z};
    attributes.forward = {0.0f, 0.0f, 1.0f};
    attributes.up = {0.0f, 1.0f, 0.0f};

    FMOD_Studio_EventInstance_Set3DAttributes(instance, &attributes);
}

void FmodSoundEngine::setPitch(CMP::sound* soundComponent, float pitch) {
    if (!soundComponent) {
        return;
    }

    soundComponent->pitch = pitch;
    FMOD_STUDIO_EVENTINSTANCE* instance = getInstanceFromComponent(soundComponent);
    if (instance) {
        FMOD_Studio_EventInstance_SetPitch(instance, pitch);
    }
}

void FmodSoundEngine::setLooping(CMP::sound* soundComponent, bool loop) {
    if (soundComponent) {
        soundComponent->loop = loop;
    }
}

bool FmodSoundEngine::isPlaying(const CMP::sound* soundComponent) const {
    if (!soundComponent) {
        return false;
    }

    FMOD_STUDIO_EVENTINSTANCE* instance = const_cast<FmodSoundEngine*>(this)->getInstanceFromComponent(soundComponent);
    if (!instance) {
        return false;
    }

    FMOD_STUDIO_PLAYBACK_STATE state = FMOD_STUDIO_PLAYBACK_STOPPED;
    if (FMOD_Studio_EventInstance_GetPlaybackState(instance, &state) != FMOD_OK) {
        return false;
    }

    return state == FMOD_STUDIO_PLAYBACK_PLAYING;
}

float FmodSoundEngine::getDuration(const CMP::sound* soundComponent) const {
    if (!soundComponent) {
        return 0.0f;
    }

    FMOD_STUDIO_EVENTINSTANCE* instance = const_cast<FmodSoundEngine*>(this)->getInstanceFromComponent(soundComponent);
    if (!instance) {
        return 0.0f;
    }

    FMOD_STUDIO_EVENTDESCRIPTION* desc = nullptr;
    if (FMOD_Studio_EventInstance_GetDescription(instance, &desc) != FMOD_OK || !desc) {
        return 0.0f;
    }

    int lengthMs = 0;
    FMOD_Studio_EventDescription_GetLength(desc, &lengthMs);
    return static_cast<float>(lengthMs) / 1000.0f;
}

float FmodSoundEngine::getCurrentTime(const CMP::sound* soundComponent) const {
    if (!soundComponent) {
        return 0.0f;
    }

    FMOD_STUDIO_EVENTINSTANCE* instance = const_cast<FmodSoundEngine*>(this)->getInstanceFromComponent(soundComponent);
    if (!instance) {
        return 0.0f;
    }

    int positionMs = 0;
    FMOD_Studio_EventInstance_GetTimelinePosition(instance, &positionMs);
    return static_cast<float>(positionMs) / 1000.0f;
}

void FmodSoundEngine::setListenerAttributes(int listenerIndex,
                                            const AudioVec3& position,
                                            const AudioVec3& velocity,
                                            const AudioVec3& forward,
                                            const AudioVec3& up) {
    if (!coreSystem_) {
        return;
    }

    FMOD_VECTOR pos{position.x, position.y, position.z};
    FMOD_VECTOR vel{velocity.x, velocity.y, velocity.z};
    FMOD_VECTOR fwd{forward.x, forward.y, forward.z};
    FMOD_VECTOR upv{up.x, up.y, up.z};

    FMOD_System_Set3DListenerAttributes(coreSystem_, listenerIndex, &pos, &vel, &fwd, &upv);
}

bool FmodSoundEngine::loadBank(const std::string& bankPath) {
    if (!studioSystem_) {
        return false;
    }

    FMOD_STUDIO_BANK* bank = nullptr;
    const FMOD_RESULT result = FMOD_Studio_System_LoadBankFile(studioSystem_, bankPath.c_str(), FMOD_STUDIO_LOAD_BANK_NORMAL, &bank);
    if (result != FMOD_OK) {
        std::cerr << "[FMOD] Failed to load bank " << bankPath << ": " << FMOD_ErrorString(result) << std::endl;
        return false;
    }

    return true;
}

void FmodSoundEngine::registerSound(const std::string& soundId, const std::string& eventPath) {
    soundRegistry_[soundId] = eventPath;
}

bool FmodSoundEngine::loadSoundConfig(const std::string& configPath) {
    std::ifstream file(configPath);
    if (!file.is_open()) {
        std::cerr << "[FMOD] Could not open sound config: " << configPath << std::endl;
        return false;
    }

    std::string line;
    bool inSounds = false;
    int soundCount = 0;

    while (std::getline(file, line)) {
        const size_t start = line.find_first_not_of(" \t\n\r");
        if (start == std::string::npos) {
            continue;
        }

        const size_t end = line.find_last_not_of(" \t\n\r,");
        line = line.substr(start, end - start + 1);

        if (line.find("\"sounds\"") != std::string::npos) {
            inSounds = true;
            continue;
        }

        if (inSounds && line.find('}') != std::string::npos) {
            inSounds = false;
            break;
        }

        if (inSounds && line.find(':') != std::string::npos && line.find('"') != std::string::npos) {
            const size_t firstQuote = line.find('"');
            const size_t secondQuote = line.find('"', firstQuote + 1);
            const size_t colon = line.find(':', secondQuote);
            const size_t thirdQuote = line.find('"', colon);
            const size_t fourthQuote = line.find('"', thirdQuote + 1);

            if (firstQuote != std::string::npos && fourthQuote != std::string::npos) {
                const std::string soundId = line.substr(firstQuote + 1, secondQuote - firstQuote - 1);
                const std::string eventPath = line.substr(thirdQuote + 1, fourthQuote - thirdQuote - 1);
                registerSound(soundId, eventPath);
                ++soundCount;
            }
        }
    }

    return soundCount > 0;
}

void FmodSoundEngine::shutdown() {
    if (!isInitialized_) {
        return;
    }

    for (auto& kv : instancePool_) {
        if (kv.second) {
            FMOD_Studio_EventInstance_Stop(kv.second, FMOD_STUDIO_STOP_IMMEDIATE);
            FMOD_Studio_EventInstance_Release(kv.second);
        }
    }

    instancePool_.clear();
    eventDescriptions_.clear();
    soundRegistry_.clear();

    if (masterBank_) {
        FMOD_Studio_Bank_Unload(masterBank_);
        masterBank_ = nullptr;
    }

    if (masterStringsBank_) {
        FMOD_Studio_Bank_Unload(masterStringsBank_);
        masterStringsBank_ = nullptr;
    }

    if (studioSystem_) {
        FMOD_Studio_System_Release(studioSystem_);
        studioSystem_ = nullptr;
    }

    coreSystem_ = nullptr;
    isInitialized_ = false;
}

} // namespace AUDIO
