#pragma once

#include <GLFW/glfw3.h>

#include "../NeverMind.hpp"
#include "KeyCode.hpp"
#include "MouseButtonCode.hpp"
#include "input.hpp"

namespace NM
{

    struct miTeclado : public input
    {

        miTeclado() = default;
        void init( NeverMind const& renderer ) override
        {
            window = renderer.getWindow();
        }
        KeyCode getPressedKey() override
        {
            for (int key = 0; key <= GLFW_KEY_LAST; ++key)
            {
                if (glfwGetKey(window, key) == GLFW_PRESS)
                    return static_cast<KeyCode>(key);
            }
            return KeyCode::KEYCODE_NONE;
        }
        KeyCode getKeyDown() override
        {
            for (int key = 0; key <= GLFW_KEY_LAST; ++key)
            {
                int current = glfwGetKey(window, key);
                bool pressedNow = (current == GLFW_PRESS);
                bool pressedBefore = previousKeys[key];

                previousKeys[key] = pressedNow;

                if (pressedNow && !pressedBefore)
                    return static_cast<KeyCode>(key);
            }
            return KEYCODE_NONE;
        }
        bool pressedKey(int tecla) override { return glfwGetKey(window, tecla) == GLFW_PRESS; }

        bool justPressedKey(int tecla) override
        {
            int current = glfwGetKey(window, tecla);

            bool pressedNow = (current == GLFW_PRESS);
            bool pressedBefore = previousKeys[tecla];

            previousKeys[tecla] = pressedNow;

            return pressedNow && !pressedBefore;
        }

        bool notPressedKey(int tecla) override { return glfwGetKey(window, tecla) == GLFW_RELEASE; }

        float mouseX() override
        {
            double x, y;
            glfwGetCursorPos(window, &x, &y);
            return static_cast<float>(x);
        }

        float mouseY() override
        {
            double x, y;
            glfwGetCursorPos(window, &x, &y);
            return static_cast<float>(y);
        }

        bool mouseButtonJustPressed(int button) override
        {
            int current = glfwGetMouseButton(window, button);

            bool pressedNow = (current == GLFW_PRESS);
            bool pressedBefore = previousMouse[button];

            previousMouse[button] = pressedNow;

            return pressedNow && !pressedBefore;
        }

      private:
        GLFWwindow *window{};

        bool previousKeys[GLFW_KEY_LAST + 1]{false};
        bool previousMouse[GLFW_MOUSE_BUTTON_LAST + 1]{false};
    };

} // namespace NM
