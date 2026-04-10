#include "AnimationSystem.hpp"
#include "../ECS/Entity.hpp"
#include "../ECS/EntityManager.hpp"

namespace SYS
{
    void AnimationSystem::update(EntityManager &entityManager) { setRotation(entityManager); }

    void AnimationSystem::setRotation(EntityManager &entityManager)
    {
        entityManager.entities.ForEach(
            [&](Entity &en)
            {
                if (en.HasComponentPair<CMP::render, CMP::animation>())
                {
                    auto& render = *entityManager.render_comp.Get(&en);
                    CMP::animation *anim = entityManager.animation_comp.Get(&en);
                    render.position += anim->speedDelta;
                    render.rotation += anim->rotationDelta.y_;
                }
            });
    }
} // namespace SYS