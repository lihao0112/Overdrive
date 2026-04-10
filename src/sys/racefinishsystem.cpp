#include "racefinishsystem.hpp"

#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"
#include "../cmp/physic.hpp"
#include "../cmp/waypoint.hpp"

#include <algorithm>

namespace SYS
{
    void RaceFinishSystem::reset(float countdownSeconds)
    {
        finalCountdownDuration_ = std::max(0.0f, countdownSeconds);
        finalCountdownActive_ = false;
        finalCountdownRemaining_ = finalCountdownDuration_;

        botLapCount_.clear();
        botPrevWaypoint_.clear();
        playerHasFinished_ = false;
        finishedBotIds_.clear();
    }

    void RaceFinishSystem::startCountdown()
    {
        if (!finalCountdownActive_)
        {
            finalCountdownActive_ = true;
            finalCountdownRemaining_ = finalCountdownDuration_;
        }
    }

    void RaceFinishSystem::markPlayerFinished()
    {
        playerHasFinished_ = true;
        startCountdown();
    }

    void RaceFinishSystem::updateBots(EntityManager &entityManager, bool isHostSimulation, int totalLaps)
    {
        if (!isHostSimulation)
        {
            return;
        }

        bool anyBotFinishedNow = false;

        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (!en.HasComponentPair<CMP::waypoint_follower, CMP::physic>())
                {
                    return;
                }

                CMP::waypoint_follower *follower = entityManager.waypoint_follower_comp.Get(&en);
                if (!follower)
                {
                    return;
                }

                int currentWp = follower->current_waypoint;
                auto prevIt = botPrevWaypoint_.find(en.id);
                int prevWp = (prevIt == botPrevWaypoint_.end()) ? currentWp : prevIt->second;
                botPrevWaypoint_[en.id] = currentWp;

                if (currentWp < prevWp)
                {
                    
                    if (prevWp >= 5)
                    {
                        int &laps = botLapCount_[en.id];
                        ++laps;
                        if (laps >= totalLaps)
                        {
                            if (finishedBotIds_.insert(en.id).second)
                            {
                                anyBotFinishedNow = true;
                            }
                        }
                    }
                }
            });

        if (anyBotFinishedNow)
        {
            startCountdown();
        }
    }

    bool RaceFinishSystem::tickCountdown(float deltaTime)
    {
        if (!finalCountdownActive_)
        {
            return false;
        }

        finalCountdownRemaining_ -= std::max(0.0f, deltaTime);
        if (finalCountdownRemaining_ <= 0.0f)
        {
            finalCountdownRemaining_ = 0.0f;
            return true;
        }

        return false;
    }

    bool RaceFinishSystem::isCountdownActive() const
    {
        return finalCountdownActive_;
    }

    float RaceFinishSystem::countdownRemaining() const
    {
        return finalCountdownRemaining_;
    }

    void RaceFinishSystem::stopCountdown()
    {
        finalCountdownActive_ = false;
    }

    bool RaceFinishSystem::isPlayerFinished() const
    {
        return playerHasFinished_;
    }

    bool RaceFinishSystem::isBotFinished(uint32_t entityId) const
    {
        return finishedBotIds_.find(entityId) != finishedBotIds_.end();
    }

    bool RaceFinishSystem::hasFinishedRacers() const
    {
        return playerHasFinished_ || !finishedBotIds_.empty();
    }

    int RaceFinishSystem::getBotLapCount(uint32_t entityId) const
    {
        auto it = botLapCount_.find(entityId);
        return (it != botLapCount_.end()) ? it->second : 0;
    }
}
