#pragma once
#include "ISound.hpp"
#include "../cmp/sound.hpp"
#include <cstdint>
#include <fstream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// Forward declarations para NO exponer headers de FMOD en este archivo.
struct FMOD_SYSTEM;
struct FMOD_STUDIO_SYSTEM;
struct FMOD_STUDIO_BANK;
struct FMOD_STUDIO_EVENTDESCRIPTION;
struct FMOD_STUDIO_EVENTINSTANCE;

namespace AUDIO {

/**
 * Implementación de la fachada ISound usando FMOD Studio
 * 
 * IMPORTANTE: Esta clase NO debe exponer tipos de FMOD al código del juego.
 * Toda la interacción se realiza mediante componentes CMP::sound.
 */
class FmodSoundEngine : public ISound {
private:
    FMOD_STUDIO_SYSTEM* studioSystem_{nullptr};
    FMOD_SYSTEM* coreSystem_{nullptr};
    FMOD_STUDIO_BANK* masterBank_{nullptr};
    FMOD_STUDIO_BANK* masterStringsBank_{nullptr};
    std::unordered_map<std::string, FMOD_STUDIO_EVENTDESCRIPTION*> eventDescriptions_;
    std::unordered_map<std::string, std::string> soundRegistry_; // sound_id -> event path
    std::unordered_map<const CMP::sound*, FMOD_STUDIO_EVENTINSTANCE*> instancePool_;
    bool isInitialized_{false};
    
    // Métodos privados auxiliares
    FMOD_STUDIO_EVENTINSTANCE* getInstanceFromComponent(const CMP::sound* soundComponent);
    std::string resolveEventPath(const std::string& soundId);

public:
    FmodSoundEngine();
    ~FmodSoundEngine() override;

    // Inicialización (no forma parte de ISound pero es necesaria)
    bool init(const std::string& banksPath = "Fmod/fmod/banks");
    bool loadBank(const std::string& bankPath);
    bool loadSoundConfig(const std::string& configPath = "Fmod/audio_config.json");
    void registerSound(const std::string& soundId, const std::string& eventPath);
    void shutdown();

    // Implementación de ISound - Trabaja SOLO con componentes CMP::sound
    void update() override;
    bool createSoundInstance(CMP::sound* soundComponent) override;
    void releaseSoundInstance(CMP::sound* soundComponent) override;
    
    void play(CMP::sound* soundComponent) override;
    void stop(CMP::sound* soundComponent, bool immediate = true) override;
    void pause(CMP::sound* soundComponent) override;
    void resume(CMP::sound* soundComponent) override;
    
    void setVolume(CMP::sound* soundComponent, float volume) override;
    float getVolume(const CMP::sound* soundComponent) const override;
    
    void set3DAttributes(CMP::sound* soundComponent, const AudioVec3& position, const AudioVec3& velocity) override;
    void setPitch(CMP::sound* soundComponent, float pitch) override;
    void setLooping(CMP::sound* soundComponent, bool loop) override;
    
    bool isPlaying(const CMP::sound* soundComponent) const override;
    float getDuration(const CMP::sound* soundComponent) const override;
    float getCurrentTime(const CMP::sound* soundComponent) const override;
    
    void setListenerAttributes(int listenerIndex,
                              const AudioVec3& position,
                              const AudioVec3& velocity,
                              const AudioVec3& forward,
                              const AudioVec3& up) override;
};

} // namespace AUDIO
