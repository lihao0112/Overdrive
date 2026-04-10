#pragma once

#include "../fachada/factory/factoria.hpp"

#include <memory>

struct EntityManager;
struct Entity;

namespace NM {
    struct input;
    struct Teclado;
    struct miTeclado;
    struct NeverMind;
}

namespace SYS{
    struct InputSystem{
        explicit InputSystem( NM::NeverMind const& renderer );
        void update(EntityManager& entityManager);
        KeyCode getKeyPressed();
        KeyCode getKeyDown();
        bool keyPressed( int key );
        bool keyJustPressed( int key );
        float mouseX();
        float mouseY();
        bool mouseButtonJustPressed(int button);
        std::string keyToString(KeyCode key);

        private:
        std::unique_ptr<NM::input> realInput;
    };
}
