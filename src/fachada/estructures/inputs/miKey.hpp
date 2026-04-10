#pragma once

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "Key.hpp"

namespace NM{
    struct miKey : public Key{
        // Constructor por defecto
        miKey() = default;

        // Getters
        int getKeyForward() const override { return     W; }
        int getKeyLeft()    const override { return     A; }
        int getKeyBack()    const override { return     S; }
        int getKeyRight()   const override { return     D; }
        int getKeySpace()   const override { return Space; }
        int getKeyCameraMode() const override { return C; }
        int getKeyShift()   const override { return Shift; }
        int getKeyCtrl()    const override { return Ctrl; }
        int getKeyEsc()     const override { return Esc; }
        int getKeyY()       const override { return Y; }
        int getKeyR()       const override { return R; }
        int getKeyDown()       const override { return Down; }
        int getKeyUp()       const override { return Up; }
        int getKeyEnter()       const override { return Enter; }
        int getKeyOne()     const override { return One; }
        int getKeyTwo()     const override { return Two; }
        int getKeyThree()   const override { return Three; }
        int getKeyI()       const override { return I; }
        private:
        int W {GLFW_KEY_W}, A {GLFW_KEY_A}, S {GLFW_KEY_S}, D {GLFW_KEY_D}, Space {GLFW_KEY_SPACE}, C {GLFW_KEY_C};
        int Shift {GLFW_KEY_LEFT_SHIFT}, Ctrl {GLFW_KEY_LEFT_CONTROL}, Esc{GLFW_KEY_ESCAPE}, Y{GLFW_KEY_Y}, R{GLFW_KEY_R}, Down{GLFW_KEY_DOWN},
        Up{GLFW_KEY_UP}, Enter{GLFW_KEY_ENTER}, One{GLFW_KEY_1}, Two{GLFW_KEY_2}, Three{GLFW_KEY_3}, I{GLFW_KEY_I};
    };
}