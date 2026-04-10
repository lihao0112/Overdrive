#pragma once

namespace CMP {
    struct sound;  // Forward declaration
}

namespace AUDIO {

    struct AudioVec3 {
        float x{0.0f};
        float y{0.0f};
        float z{0.0f};
    };
    
    /* Interfaz abstracta para el motor de audio*/
    class ISound {
    public:
        virtual ~ISound() = default;
        virtual void update() = 0;
        
        virtual bool createSoundInstance(CMP::sound* soundComponent) = 0;
        virtual void releaseSoundInstance(CMP::sound* soundComponent) = 0;
        
        // Control de reproducción (operan sobre el componente sound)
        virtual void play(CMP::sound* soundComponent) = 0;
        virtual void stop(CMP::sound* soundComponent, bool immediate = true) = 0;
        virtual void pause(CMP::sound* soundComponent) = 0;
        virtual void resume(CMP::sound* soundComponent) = 0;
        
        // Volumen (0.0 a 1.0)
        virtual void setVolume(CMP::sound* soundComponent, float volume) = 0;
        virtual float getVolume(const CMP::sound* soundComponent) const = 0;

        // 3D y tono
        virtual void set3DAttributes(CMP::sound* soundComponent, const AudioVec3& position, const AudioVec3& velocity) = 0;
        virtual void setPitch(CMP::sound* soundComponent, float pitch) = 0;
        virtual void setLooping(CMP::sound* soundComponent, bool loop) = 0;
        
        // Información
        virtual bool isPlaying(const CMP::sound* soundComponent) const = 0;
        virtual float getDuration(const CMP::sound* soundComponent) const = 0;  // en segundos
        virtual float getCurrentTime(const CMP::sound* soundComponent) const = 0;  // en segundos
        
        /*Configura los atributos del listener 3D (cámara/jugador)*/
        virtual void setListenerAttributes(int listenerIndex,
                                          const AudioVec3& position,
                                          const AudioVec3& velocity,
                                          const AudioVec3& forward,
                                          const AudioVec3& up) = 0;
    };
    
} // namespace AUDIO
