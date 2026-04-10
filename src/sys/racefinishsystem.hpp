#pragma once

#include <cstdint>
#include <unordered_map>
#include <unordered_set>

struct Entity;
struct EntityManager;

namespace SYS
{
    struct RaceFinishSystem
    {
        static constexpr float DEFAULT_FINAL_COUNTDOWN_SECONDS{30.0f};

        void reset(float countdownSeconds = DEFAULT_FINAL_COUNTDOWN_SECONDS);

        void markPlayerFinished();
        void updateBots(EntityManager &entityManager, bool isHostSimulation, int totalLaps);

        // Devuelve true cuando el countdown llega a 0 y la carrera debe finalizar.
        bool tickCountdown(float deltaTime);

        bool isCountdownActive() const;
        float countdownRemaining() const;
        void stopCountdown();

        bool isPlayerFinished() const;
        bool isBotFinished(uint32_t entityId) const;
        bool hasFinishedRacers() const;

        int getBotLapCount(uint32_t entityId) const;

        // Nuevo método público para activar el countdown sin marcar al jugador como terminado
        void startCountdown();

      private:
        bool finalCountdownActive_{false};
        float finalCountdownRemaining_{DEFAULT_FINAL_COUNTDOWN_SECONDS};
        float finalCountdownDuration_{DEFAULT_FINAL_COUNTDOWN_SECONDS};

        std::unordered_map<uint32_t, int> botLapCount_{};
        std::unordered_map<uint32_t, int> botPrevWaypoint_{};
        bool playerHasFinished_{false};
        std::unordered_set<uint32_t> finishedBotIds_{};
    };
}
