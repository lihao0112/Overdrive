#pragma once
#include "../Types/Vector2.hpp"
#include "UI_Context.hpp"

struct UI_Rectangle
{
    Vector2D position; // top-left corner
    Vector2D size;     // width / height
    bool enabled = true;

    UI_Rectangle() {}

    UI_Rectangle(Vector2D pos, Vector2D sz) : position(pos), size(sz) {}
    UI_Rectangle(float posX, float posY, float sizeX, float sizeY) : position(Vector2D(posX, posY)), size(Vector2D(sizeX, sizeY)) {}

    void Scale(float scale)
    {
        position *= scale;
        size *= scale;
    }

    float Left() const { return position.x_; }
    float Right() const { return position.x_ + size.x_; }
    float Top() const { return position.y_; }
    float Bottom() const { return position.y_ + size.y_; }

    bool Contains(float x, float y) const
    {
        if (!enabled)
            return false;

        return (x >= Left() && x <= Right() && y >= Top() && y <= Bottom());
    }

    bool Contains(Vector2D point) const { return Contains(point.x_, point.y_); }

    bool IsHovered() const
    {
        if (!enabled)
            return false;

        return Contains(UIContext::Input().mouseX(), UIContext::Input().mouseY());
    }

    bool IsClicked() const { return IsHovered() && UIContext::Input().mouseButtonJustPressed(0); }
};
