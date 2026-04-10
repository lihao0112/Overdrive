#pragma once
#include <raylib.h>

namespace NM{
    struct Key{
        // Getters
        virtual int getKeyForward() const = 0;
        virtual int getKeyLeft()    const = 0;
        virtual int getKeyBack()    const = 0;
        virtual int getKeyRight()   const = 0;
        virtual int getKeySpace()   const = 0;
        virtual int getKeyCameraMode() const = 0;
        virtual int getKeyShift()   const = 0;
        virtual int getKeyCtrl()    const = 0;
        virtual int getKeyEsc()     const = 0;
        virtual int getKeyY()       const = 0;
        virtual int getKeyDown()    const = 0;
        virtual int getKeyUp()      const = 0;
        virtual int getKeyEnter()   const = 0;
        virtual int getKeyOne()     const = 0;
        virtual int getKeyTwo()     const = 0;
        virtual int getKeyThree()   const = 0;
        virtual int getKeyI()       const = 0;
        virtual int getKeyR()    const = 0;

    };
}
