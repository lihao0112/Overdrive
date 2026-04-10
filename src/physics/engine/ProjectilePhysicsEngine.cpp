#include "ProjectilePhysicsEngine.hpp"
#include "VehiclePhysicsEngine.hpp"
#include "../../ECS/Entity.hpp"
#include "../../Types/Vector3D.hpp"
#include <cmath>

namespace PHX
{
    void ProjectilePhysicsEngine::Step(const std::vector<PhysicsBodyView> &bodies, float deltaTime) const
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

            IntegrateMovement(*entry.body, entry.collision, deltaTime);
        }
    }

    void ProjectilePhysicsEngine::IntegrateMovement(CMP::physic &body, CMP::colision *collision, float deltaTime) const
    {
        const float dt = deltaTime;
        const float safeMass = (body.mass > kMinMass) ? body.mass : 1.0f;

        // Aplicar gravedad como fuerza si el proyectil está en el aire
        if (collision == nullptr || body.position.y_ > collision->groundHeight + 0.5f)
        {
            body.force.y_ += kGravity * safeMass;
        }

        // F = ma => a = F/m
        body.acceleration.x_ = body.force.x_ / safeMass;
        body.acceleration.y_ = body.force.y_ / safeMass;
        body.acceleration.z_ = body.force.z_ / safeMass;

        // v = v0 + a*t
        body.speed.x_ += body.acceleration.x_ * dt;
        body.speed.y_ += body.acceleration.y_ * dt;
        body.speed.z_ += body.acceleration.z_ * dt;

        // Aplicar fricción
        body.speed.x_ *= (1.0f - body.friction * dt);
        body.speed.y_ *= (1.0f - body.friction * dt);
        body.speed.z_ *= (1.0f - body.friction * dt);

        // Limitar velocidad máxima
        float speedMagnitude = std::sqrt(
            body.speed.x_ * body.speed.x_ +
            body.speed.y_ * body.speed.y_ +
            body.speed.z_ * body.speed.z_
        );

        if (speedMagnitude > body.maxSpeed && speedMagnitude > 0.0f)
        {
            float scale = body.maxSpeed / speedMagnitude;
            body.speed.x_ *= scale;
            body.speed.y_ *= scale;
            body.speed.z_ *= scale;
        }

        // p = p0 + v*t
        body.position.x_ += body.speed.x_ * dt;
        body.position.y_ += body.speed.y_ * dt;
        body.position.z_ += body.speed.z_ * dt;

        // Manejo del suelo (bouncing reflejado)
        if (collision != nullptr && body.position.y_ < collision->groundHeight + 0.5f)
        {
            body.position.y_ = collision->groundHeight + 0.5f;
            if (body.speed.y_ < 0.0f)
            {
                body.speed.y_ = -body.speed.y_ * 0.7f; // Bounce con amortiguación
                if (std::abs(body.speed.y_) < 1.0f)
                {
                    body.speed.y_ = 0.0f;
                }
            }
        }

        // Resetear fuerzas (deben ser aplicadas cada frame si se requieren)
        body.force = {0.0f, 0.0f, 0.0f};
    }
}
