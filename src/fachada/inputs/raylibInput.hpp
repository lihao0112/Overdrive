#pragma once

#include "KeyCode.hpp"
#include "input.hpp"
#include <raylib.h>

namespace NM
{
    struct Teclado : public input
    {
        void init( NeverMind const& renderer ) override
        {
            static_cast<void>(renderer);
        }
        KeyCode getPressedKey() override
        {
            for (int key = 0; key < 512; ++key)
            {
                if (IsKeyDown(key))
                    return static_cast<KeyCode>(key);
            }

            return KEYCODE_NONE;
        }
        KeyCode getKeyDown() override
        {
            for (int key = 0; key <= 511; ++key) // Raylib KEY_LAST = 511
            {
                bool pressedNow = IsKeyDown(static_cast<KeyboardKey>(key));
                bool pressedBefore = previousKeys[key]; // previous frame

                previousKeys[key] = pressedNow; // update for next frame

                if (pressedNow && !pressedBefore)
                    return static_cast<KeyCode>(key);
            }

            return KEYCODE_NONE;
        }
        bool pressedKey(int tecla) override { return IsKeyDown(tecla); }
        bool justPressedKey(int tecla) override { return IsKeyPressed(tecla); }
        bool notPressedKey(int tecla) override { return IsKeyUp(tecla); }
        float mouseX() override { return GetMousePosition().x; }
        float mouseY() override { return GetMousePosition().y; }
        bool mouseButtonJustPressed(int button) override { return IsMouseButtonPressed(button); }

      private:
        bool previousKeys[512]{false};
        bool previousMouse[8]{false};
    };
} // namespace NM
