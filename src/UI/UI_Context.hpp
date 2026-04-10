#pragma once

#include "../sys/inputsystem.hpp"
#include "../sys/rendersystem.hpp"

namespace UIContext
{
    inline SYS::RenderSystem *renderSystem = nullptr;
    inline SYS::InputSystem *inputSystem = nullptr;

    inline void Bind(SYS::RenderSystem &render, SYS::InputSystem &input)
    {
        renderSystem = &render;
        inputSystem = &input;
    }

    inline SYS::RenderSystem &Render() { return *renderSystem; }
    inline SYS::InputSystem &Input() { return *inputSystem; }
}
