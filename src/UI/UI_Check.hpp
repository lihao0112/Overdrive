#pragma once
#include "UI_Image.hpp"
#include "UI_Rectangle.hpp"

struct UI_Check
{
    int32_t id{-1};

    UI_Image background;
    UI_Image check;

    bool checked = false;
    bool enabled = true;
    bool isBackground = true;

    UI_Rectangle triggerRect{};

    UI_Check(const UI_Image &&background, const UI_Image &&check) : background(background), check(check) { Update(); }

    UI_Check() {}

    void Scale(float scale)
    {
        background.Scale(scale);
        check.Scale(scale);
        triggerRect.Scale(scale);
    }

    void Update()
    {
        float bx = background.position.x_;
        float by = background.position.y_;
        float bw = background.size.x_;
        float bh = background.size.y_;

        triggerRect = {bx, by, bw, bh};

        float cx = bx + (bw - check.size.x_) / 2.0f;
        float cy = by + (bh - check.size.y_) / 2.0f;
        check.position = Vector2D(cx, cy);

        background.Update();
        check.Update();
    }

    void Draw()
    {
        if (!enabled)
            return;
        HandleInput();
        background.Draw();

        if (checked)
            check.Draw();
    }
    void Enable()
    {
        if (!enabled)
        {
            enabled = true;
        }
    }
    void Disable()
    {
        if (enabled)
        {
            enabled = false;
        }
    }

    void HandleInput()
    {
        if (!enabled)
            return;

        if (triggerRect.IsClicked())
        {
            checked = !checked;
        }
    }

    bool IsHovered() const { return triggerRect.IsHovered(); }
};
