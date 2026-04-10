#pragma once

#include "Key.hpp"

#include <raylib.h>

namespace NM{
    struct raylibKey : public Key{
        // Constructor por defecto
        raylibKey() = default;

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
        int getKeyOne()       const override { return One; }
        int getKeyTwo()       const override { return Two; }
        int getKeyThree()     const override { return Three; }
        int getKeyI()         const override { return I; }


        private:
        int W {KEY_W}, A {KEY_A}, S {KEY_S}, D {KEY_D}, Space {KEY_SPACE}, C {KEY_C};
        int Shift {KEY_LEFT_SHIFT}, Ctrl {KEY_LEFT_CONTROL}, Esc{KEY_ESCAPE}, Y{KEY_Y}, R{KEY_R}, Down{KEY_DOWN},
        Up{KEY_UP}, Enter{KEY_ENTER}, One{KEY_ONE}, Two{KEY_TWO}, Three{KEY_THREE}, I{KEY_I};
    };
}