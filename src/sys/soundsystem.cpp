#include "soundsystem.hpp"

#include <cstdint>
#include <iostream>

namespace SYS
{

    SoundSystem::SoundSystem(AUDIO::FmodSoundEngine &engine) : engine_{&engine} {}

    void SoundSystem::update(EntityManager &entityManager)
    {
        if (!engine_)
        {
            return;
        }
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponent<CMP::sound>())
                {
                    CMP::sound *sc = entityManager.sound_comp.Get(&en);
                    if (sc->sound_id.empty())
                    {
                        return;
                    }

                    // Auto-play al crear
                    if (sc->playOnStart && sc->state == CMP::SoundState::Inactive)
                    {
                        sc->state = CMP::SoundState::Play;
                    }

                    // Control de estado
                    switch (sc->state)
                    {
                    case CMP::SoundState::Play:
                        // Crear instancia si no existe
                        if (!engine_->createSoundInstance(sc))
                        {
                            std::cerr << "[SoundSystem] Failed to create sound instance for " << sc->sound_id << std::endl;
                            break;
                        }
                        // Reproducir
                        engine_->play(sc);
                        sc->state = CMP::SoundState::Playing;
                        sc->dirtyVolume = sc->dirtyPitch = sc->dirtyParameters = false;
                        break;
                    case CMP::SoundState::Stop:
                        engine_->stop(sc, true);
                        sc->state = CMP::SoundState::Stopped;
                        break;
                    case CMP::SoundState::Pause:
                        engine_->pause(sc);
                        sc->state = CMP::SoundState::Paused;
                        break;
                    case CMP::SoundState::Resume:
                        engine_->resume(sc);
                        sc->state = CMP::SoundState::Playing;
                        break;
                    default:
                        break;
                    }

                    // Actualizar propiedades en instancias activas
                    if (sc->state == CMP::SoundState::Playing || sc->state == CMP::SoundState::Paused)
                    {
                        if (sc->dirtyVolume)
                        {
                            engine_->setVolume(sc, sc->volume);
                            sc->dirtyVolume = false;
                        }

                        if (sc->dirtyPitch)
                        {
                            engine_->setPitch(sc, sc->pitch);
                            sc->dirtyPitch = false;
                        }

                        if (sc->dirtyParameters)
                        {
                            // Los parámetros se aplican en play(), pero si cambian durante reproducción:
                            for (const auto &param : sc->parameters)
                            {
                                // Nota: necesitarías un método setParameter individual o volver a reproducir
                                // Por ahora los parámetros solo se aplican al inicio con play()
                            }
                            sc->dirtyParameters = false;
                        }

                        if (sc->is3d && en.HasComponent<CMP::physic>())
                        {
                            const CMP::physic *phys = entityManager.physics_comp.Get(&en);
                            AUDIO::AudioVec3 pos{phys->position.x_, phys->position.y_, phys->position.z_};
                            AUDIO::AudioVec3 vel{phys->speed.x_, phys->speed.y_, phys->speed.z_};
                            engine_->set3DAttributes(sc, pos, vel);
                            sc->dirtyTransform = false;
                        }
                    }
                }
            }); // Actualizar componentes de sonido

        // Actualizar listeners
        int listenerIndex = 0;
        entityManager.listener_comp.ForEach(
            [&](CMP::listener &lst)
            {
                AUDIO::AudioVec3 pos{lst.position.x_, lst.position.y_, lst.position.z_};
                AUDIO::AudioVec3 vel{lst.velocity.x_, lst.velocity.y_, lst.velocity.z_};
                AUDIO::AudioVec3 fwd{lst.forward.x_, lst.forward.y_, lst.forward.z_};
                AUDIO::AudioVec3 up{lst.up.x_, lst.up.y_, lst.up.z_};
                engine_->setListenerAttributes(listenerIndex, pos, vel, fwd, up);
                ++listenerIndex;
            });

        // Update del motor FMOD
        engine_->update();
    }

} // namespace SYS
