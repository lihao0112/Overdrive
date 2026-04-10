#include "VehiclePhysicsEngine.hpp"

#include <cmath>

namespace
{
    constexpr float kGravity = -9.8f;
    constexpr float kMinMass = 0.0001f;
    constexpr float kDegreesToRadians = 3.14159265359f / 180.0f;
    constexpr float kNitroTopSpeedMultiplier = 1.03f;
    constexpr float kNitroForceScale = 0.38f;
    constexpr float kDriftNitroRegenScale = 0.60f;
    constexpr float kDriftNitroGainPerSecond = 0.35f;
    constexpr float kPassiveNitroRegenPerSecond = 0.05f;
    constexpr float kSpeedRecoveryRate = 0.85f;
    constexpr float kAbsoluteNitroSpeedLimit = 110.0f; // km/h o unidades del juego
}

namespace PHX
{
    void VehiclePhysicsEngine::Step(const std::vector<PhysicsBodyView> &bodies, float deltaTime) const
    {
        if (deltaTime <= 0.0f)
        {
            return;
        }

        for (const PhysicsBodyView &entry : bodies)
        {
            if (entry.body == nullptr)
            {
                continue;
            }

            IntegrateRotation(*entry.body, deltaTime);
            IntegrateMovement(*entry.body, entry.collision, deltaTime);
        }
    }

    void VehiclePhysicsEngine::IntegrateRotation(CMP::physic &body, float deltaTime) const
    {
        if (body.wallDeflectTimer > 0.0f)
        {
            body.rotationDelta = 0.0f;
            body.currentTurn = 0.0f;
            return;
        }

        const float horizontalSpeedMagnitude =
            static_cast<float>(std::sqrt(body.speed.x_ * body.speed.x_ + body.speed.z_ * body.speed.z_));

        const float safeMaxSpeed = (body.maxSpeed > 0.0f) ? body.maxSpeed : 1.0f;
        float turnMultiplier = horizontalSpeedMagnitude / safeMaxSpeed;
        if (turnMultiplier < 0.35f && horizontalSpeedMagnitude > 0.5f)
        {
            turnMultiplier = 0.35f;
        }
        if (turnMultiplier > 1.0f)
        {
            turnMultiplier = 1.0f;
        }

        const float turnAngle = 165.0f * turnMultiplier * deltaTime;

        body.rotation += body.rotationDelta * turnAngle;
    }

    void VehiclePhysicsEngine::IntegrateMovement(CMP::physic &body, CMP::colision *collision, float deltaTime) const
    {
        const float dt = deltaTime;

        if (body.wallDeflectTimer > 0.0f)
        {
            body.wallDeflectTimer = std::max(0.0f, body.wallDeflectTimer - dt);

            const float safeDuration = std::max(0.001f, body.wallDeflectDuration);
            const float factor = body.wallDeflectTimer / safeDuration;
            const float currentDeflectSpeed = body.wallDeflectSpeed * factor * 0.85f;

            body.moveForce = 0.0f;
            body.rotationDelta = 0.0f;
            body.currentTurn = 0.0f;
            body.speed.x_ = body.wallDeflectDir.x_ * currentDeflectSpeed;
            body.speed.z_ = body.wallDeflectDir.z_ * currentDeflectSpeed;

            body.position.x_ += body.speed.x_ * dt;
            body.position.z_ += body.speed.z_ * dt;

            body.acceleration.y_ = kGravity;
            body.speed.y_ += body.acceleration.y_ * dt;
            body.position.y_ += body.speed.y_ * dt;

            if (collision != nullptr)
            {
                body.position.y_ = collision->groundHeight;
                body.speed.y_ = 0.0f;
            }

            if (body.wallDeflectTimer <= 0.0f)
            {
                body.wallDeflectDuration = 0.0f;
                body.wallDeflectSpeed = 0.0f;
                body.wallDeflectDir = {0.0f, 0.0f, 0.0f};
                body.speed.x_ *= 0.1f;
                body.speed.z_ *= 0.1f;
            }
            return;
        }

        const float headingRadians = body.rotation * kDegreesToRadians;

        body.dir = {static_cast<float>(std::sin(headingRadians)), 0.0f, static_cast<float>(std::cos(headingRadians))};
        const Vector3D right = {body.dir.z_, 0.0f, -body.dir.x_};

        body.force.x_ += body.moveForce * body.dir.x_;
        body.force.z_ += body.moveForce * body.dir.z_;

        float forwardSpeed = body.speed.x_ * body.dir.x_ + body.speed.z_ * body.dir.z_;
        float lateralSpeed = body.speed.x_ * right.x_ + body.speed.z_ * right.z_;

        const float safeMass = (body.mass > kMinMass) ? body.mass : 1.0f;
        if (!body.brake)
        {
            forwardSpeed += body.moveForce / safeMass * dt;
        }

        float speedCapMultiplier = 1.0f;

        // Nitro boost: aplica empuje adicional hacia delante mientras este activo y con carga.
        if (body.nitroActive)
        {
            if (body.nitroAmount > 0.0f)
            {
                forwardSpeed += (body.nitroForce * kNitroForceScale) / safeMass * dt;
                speedCapMultiplier = kNitroTopSpeedMultiplier;

                // Patada inicial al activar nitro para una respuesta inmediata.
                if (body.nitroJustActivated)
                {
                    forwardSpeed += body.nitroInitialKick / safeMass;
                    body.nitroJustActivated = false;
                }

                body.nitroAmount -= body.nitroConsumptionRate * dt;
                if (body.nitroAmount <= 0.0f)
                {
                    body.nitroAmount = 0.0f;
                    body.nitroActive = false;
                    body.nitroJustActivated = false;
                    body.nitroForce = 42.0f;
                }
            }
            else
            {
                body.nitroAmount = 0.0f;
                body.nitroActive = false;
                body.nitroJustActivated = false;
                body.nitroForce = 42.0f;
            }
        }
        else
        {
            body.nitroJustActivated = false;
        }

        // Recarga de nitro durante derrape.
        if (body.drifting)
        {
            body.driftTimer += dt;
            body.nitroBoostAccumulated += kDriftNitroGainPerSecond * dt;
            if (body.nitroBoostAccumulated > 1.0f)
            {
                body.nitroBoostAccumulated = 1.0f;
            }

            body.nitroAmount += (body.nitroRegenRate * kDriftNitroRegenScale) * dt;
            if (body.nitroAmount > 1.0f)
            {
                body.nitroAmount = 1.0f;
            }
        }
        else if (!body.nitroActive)
        {
            // Recarga pasiva lenta para que el nitro suba con el tiempo.
            body.nitroAmount += kPassiveNitroRegenPerSecond * dt;
            if (body.nitroAmount > 1.0f)
            {
                body.nitroAmount = 1.0f;
            }
        }

        lateralSpeed += body.rotationDelta * forwardSpeed * body.steerStrength * dt;

        if (body.brake)
        {
            forwardSpeed -= forwardSpeed * (body.friction * 3.0f) * dt;
        }
        else
        {
            forwardSpeed -= forwardSpeed * body.friction * dt;
        }

        lateralSpeed -= lateralSpeed * body.lateralFriction * dt;

        body.speed.x_ = body.dir.x_ * forwardSpeed + right.x_ * lateralSpeed;
        body.speed.z_ = body.dir.z_ * forwardSpeed + right.z_ * lateralSpeed;

        const float speedMagnitude = static_cast<float>(std::sqrt(body.speed.x_ * body.speed.x_ + body.speed.z_ * body.speed.z_));
        float effectiveMaxSpeed = body.maxSpeed * speedCapMultiplier;
        if (body.nitroActive && effectiveMaxSpeed > kAbsoluteNitroSpeedLimit)
        {
            effectiveMaxSpeed = kAbsoluteNitroSpeedLimit;
        }
        if (speedMagnitude > effectiveMaxSpeed && speedMagnitude > 0.0f)
        {
            if (body.nitroActive)
            {
                // Con nitro activo mantenemos un cap estricto para evitar runaway speed.
                body.speed.x_ = (body.speed.x_ / speedMagnitude) * effectiveMaxSpeed;
                body.speed.z_ = (body.speed.z_ / speedMagnitude) * effectiveMaxSpeed;
            }
            else
            {
                // Sin nitro, devolvemos la velocidad al cap normal de forma progresiva.
                float recoveredSpeed = speedMagnitude - (speedMagnitude - effectiveMaxSpeed) * std::clamp(kSpeedRecoveryRate * dt, 0.0f, 1.0f);
                body.speed.x_ = (body.speed.x_ / speedMagnitude) * recoveredSpeed;
                body.speed.z_ = (body.speed.z_ / speedMagnitude) * recoveredSpeed;
            }
        }

        body.position.x_ += body.speed.x_ * dt;
        body.position.z_ += body.speed.z_ * dt;
        body.position.y_ += body.speed.y_ * dt;

        body.acceleration.y_ = kGravity;
        body.speed.y_ += body.acceleration.y_ * dt;

        if (collision != nullptr)
        {
            body.position.y_ = collision->groundHeight;
            body.speed.y_ = 0.0f;
        }
    }
}
