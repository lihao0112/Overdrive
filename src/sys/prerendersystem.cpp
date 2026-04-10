#include "prerendersystem.hpp"
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"

namespace SYS
{
    void PreRenderSystem::update(EntityManager &entityManager)
    {
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponentPair<CMP::render, CMP::physic>())
                {
                    CMP::render *render = entityManager.render_comp.Get(&en);
                    CMP::physic *physic = entityManager.physics_comp.Get(&en);
                    render->position = physic->position;
                    render->axis_of_rotation = physic->axis_of_rotation;
                    render->rotation = physic->rotation;
                }
            });
    }
} // namespace SYS
