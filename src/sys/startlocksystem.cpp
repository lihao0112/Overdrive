#include "startlocksystem.hpp"

#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../cmp/physic.hpp"
#include <cmath>

namespace SYS
{
    void StartLockSystem::reset(float durationSeconds)
    {
        lockTimer_ = durationSeconds;
        goDisplayTimer_ = 0.0f;
        soundPlayed3_ = false;
        soundPlayed2_ = false;
        soundPlayed1_ = false;
        soundPlayedGo_ = false;
    }

    bool StartLockSystem::isUnlocked() const
    {
        return lockTimer_ <= 0.0f && goDisplayTimer_ <= 0.0f;
    }

    bool StartLockSystem::shouldShowCountdown() const
    {
        return lockTimer_ > 0.0f || goDisplayTimer_ > 0.0f;
    }

    float StartLockSystem::remainingTime() const
    {
        return lockTimer_;
    }

    std::string StartLockSystem::getCountdownText() const
    {
        if (goDisplayTimer_ > 0.0f) {
            return "GO!";
        }
        
        if (lockTimer_ <= 0.0f) {
            return "";
        }
        
        int seconds = static_cast<int>(std::ceil(lockTimer_));
        
        // Mostrar 3, 2, 1, GO!
        if (seconds > 3) {
            return "READY";
        } else if (seconds >= 1) {
            return std::to_string(seconds);
        } else {
            return "GO!";
        }
    }

    bool StartLockSystem::shouldPlayCountdownSound() const
    {
        if (goDisplayTimer_ > 0.0f && !soundPlayedGo_) {
            return true; // Sonido GO!
        }
        
        int seconds = static_cast<int>(std::ceil(lockTimer_));
        
        if (seconds == 3 && !soundPlayed3_) {
            return true;
        } else if (seconds == 2 && !soundPlayed2_) {
            return true;
        } else if (seconds == 1 && !soundPlayed1_) {
            return true;
        }
        
        return false;
    }

    void StartLockSystem::resetSoundFlag()
    {
        if (goDisplayTimer_ > 0.0f) {
            soundPlayedGo_ = true;
        } else {
            int seconds = static_cast<int>(std::ceil(lockTimer_));
            if (seconds == 3) {
                soundPlayed3_ = true;
            } else if (seconds == 2) {
                soundPlayed2_ = true;
            } else if (seconds == 1) {
                soundPlayed1_ = true;
            }
        }
    }

    bool StartLockSystem::update(EntityManager &entityManager, Entity *playerEntity, float deltaTime)
    {
        if (lockTimer_ > 0.0f)
        {
            lockTimer_ -= deltaTime;
            if (lockTimer_ < 0.0f)
            {
                lockTimer_ = 0.0f;
                // Iniciar timer para mostrar "GO!"
                goDisplayTimer_ = GO_DISPLAY_SECONDS;
            }
        }
        else if (goDisplayTimer_ > 0.0f)
        {
            goDisplayTimer_ -= deltaTime;
            if (goDisplayTimer_ < 0.0f)
            {
                goDisplayTimer_ = 0.0f;
            }
        }

        if (!isUnlocked() && playerEntity)
        {
            if (CMP::physic *phys = entityManager.physics_comp.Get(playerEntity))
            {
                phys->speed = {0.f, 0.f, 0.f};
                phys->force = {0.f, 0.f, 0.f};
                phys->acceleration = {0.f, 0.f, 0.f};
                phys->moveForce = 0.f;
                phys->rotationDelta = 0.f;
                phys->currentTurn = 0.f;
            }
        }

        return isUnlocked();
    }
}
