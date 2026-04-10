#pragma once
#include <string>

struct EntityManager;
struct Entity;

namespace SYS
{
    struct StartLockSystem
    {
        static constexpr float DEFAULT_LOCK_SECONDS{3.0f};
        static constexpr float GO_DISPLAY_SECONDS{1.0f}; // Tiempo adicional para mostrar "GO!"

        void reset(float durationSeconds = DEFAULT_LOCK_SECONDS);
        bool isUnlocked() const;
        bool shouldShowCountdown() const; // Nueva función para verificar si debe mostrar cuenta atrás
        bool update(EntityManager &entityManager, Entity *playerEntity, float deltaTime);
        float remainingTime() const;
        std::string getCountdownText() const;
        bool shouldPlayCountdownSound() const;
        void resetSoundFlag();

      private:
        float lockTimer_{0.0f};
        float goDisplayTimer_{0.0f}; // Timer para mostrar "GO!"
        bool soundPlayed3_{false};
        bool soundPlayed2_{false};
        bool soundPlayed1_{false};
        bool soundPlayedGo_{false};
    };
}
