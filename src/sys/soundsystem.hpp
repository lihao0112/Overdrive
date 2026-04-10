#pragma once

#include "../ECS/EntityManager.hpp"
#include "../ECS/Entity.hpp"
#include "../audio/FmodSoundEngine.hpp"

namespace SYS {

struct SoundSystem {
    explicit SoundSystem(AUDIO::FmodSoundEngine& engine);

    SoundSystem(SoundSystem const&) = delete;
    SoundSystem& operator=(SoundSystem const&) = delete;
    SoundSystem(SoundSystem&&) = delete;
    SoundSystem& operator=(SoundSystem&&) = delete;

    void update(EntityManager& entityManager);

private:
    AUDIO::FmodSoundEngine* engine_{nullptr};
};

} // namespace SYS
