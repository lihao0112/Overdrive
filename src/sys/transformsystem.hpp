#pragma once

struct EntityManager;
struct Entity;

namespace NM { struct Node; }

namespace SYS
{
    struct TransformSystem
    {
        void update(EntityManager& entityManager, float deltaTime);

        void pullFromScene(EntityManager& entityManager);
        void pushToScene(EntityManager& entityManager);
        
        void applyDriftEffects( Entity& en, EntityManager& entityManager, float deltaTime);
        void applyNitroEffects(Entity& en, EntityManager& entityManager, float deltaTime);
        void applySuspensionEffects(Entity& en, EntityManager& entityManager, float deltaTime);
        void applyShakeEffects(Entity& en, EntityManager& entityManager, float deltaTime);
        void updateVisualTransforms(Entity& en, EntityManager& entityManager, float deltaTime);

        void setSceneRoot(NM::Node* root);

      private:
        void syncSceneGraphFromRender(EntityManager& entityManager);
        NM::Node* sceneRoot_{ nullptr };
    };
}
