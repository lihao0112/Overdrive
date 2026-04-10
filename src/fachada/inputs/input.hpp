#pragma once


#include "KeyCode.hpp"

namespace NM{
    struct NeverMind;
}
namespace NM{
    struct input{
        virtual void init( NeverMind const& renderer ) = 0;
        virtual KeyCode getPressedKey() = 0;
        virtual KeyCode getKeyDown() = 0;
        virtual bool pressedKey   ( int tecla ) = 0;
        virtual bool justPressedKey( int tecla ) = 0;
        virtual bool notPressedKey( int tecla ) = 0;
        virtual float mouseX() = 0;
        virtual float mouseY() = 0;
        virtual bool mouseButtonJustPressed(int button) = 0;
    };
}
