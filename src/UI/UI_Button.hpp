#pragma once
#include "UI_Color.hpp"
#include "UI_Image.hpp"
#include "UI_Rectangle.hpp"
#include "UI_Text.hpp"
#include "UI_Types.hpp"
#include <algorithm>

struct UI_Button
{
    int32_t id{-1};

    UI_Image background;
    UI_Text label;

    UI_Alignment alignment = Center;

    float paddingX = 0.0f;
    float paddingY = 0.0f;

    bool enabled = true;
    bool isBackground = true;

    UI_Color hoverColor{}, selectedColor{};
    UI_Button(const UI_Image &&image, const UI_Text &&text, UI_Alignment align = Center, float padX = 0.0f, float padY = 0.0f,
              UI_Color hover = UI_Color::Auto, UI_Color selected = UI_Color::Auto)
        : background(image), label(text), alignment(align), paddingX(padX), paddingY(padY), hoverColor(hover), selectedColor(selected)
    {
        if (hoverColor.automatic)
        {
            hoverColor = UI_Color(static_cast<unsigned char>(std::clamp(background.tint.r * 0.9f, 0.0f, 255.0f)),
                                  static_cast<unsigned char>(std::clamp(background.tint.g * 0.9f, 0.0f, 255.0f)),
                                  static_cast<unsigned char>(std::clamp(background.tint.b * 0.9f, 0.0f, 255.0f)), background.tint.a);
        }

        if (selectedColor.automatic)
        {
            selectedColor =
                UI_Color(static_cast<unsigned char>(std::clamp(background.tint.r * 1.3f, 0.0f, 255.0f)),
                         static_cast<unsigned char>(std::clamp(background.tint.g * 1.3f, 0.0f, 255.0f)),
                         static_cast<unsigned char>(std::clamp(background.tint.b * 1.3f, 0.0f, 255.0f)), background.tint.a);
        }

        Update();
    }

    UI_Button() {}

    void Scale(float scale)
    {
        background.Scale(scale);
        label.Scale(scale);
        triggerRect.Scale(scale);
    }

    void SetPadding(float x, float y)
    {
        paddingX = x;
        paddingY = y;
        Update();
    }

    void SetAlignment(UI_Alignment align)
    {
        alignment = align;
        Update();
    }

    bool IsHovered() const { return triggerRect.IsHovered(); }

    bool IsClicked() const { return triggerRect.IsClicked(); }

    bool IsSelected() const { return isSelected; }

    void Select() { isSelected = true; }

    void Unselect() { isSelected = false; }

    void Enable()
    {
        if (!enabled)
        {
            enabled = true;
            triggerRect.enabled = true;
        }
    }
    void Disable()
    {
        if (enabled)
        {
            enabled = false;
            triggerRect.enabled = false;
        }
    }

    void Draw()
    {
        if (!enabled)
            return;
        if (IsSelected())
        {
            UI_Color tint = background.tint;
            background.tint = selectedColor;
            if (!draw_isSelected)
            {
                background.Update();
                draw_isSelected = true;
            }
            background.Draw();
            background.tint = tint;
        }
        else if (IsHovered())
        {
            UI_Color tint = background.tint;
            background.tint = hoverColor;
            if (!draw_isHovered)
            {
                background.Update();
                draw_isHovered = true;
            }
            background.Draw();
            background.tint = tint;
        }
        else
        {
            if (draw_isHovered || draw_isSelected)
            {
                draw_isHovered = false;
                draw_isSelected = false;
                background.Update();
            }
            background.Draw();
        }
        label.Draw();
    }

  private:
    void Update()
    {
        float bx = background.position.x_;
        float by = background.position.y_;
        float bw = background.size.x_;
        float bh = background.size.y_;
        triggerRect = {bx, by, bw, bh};

        int textWidth = 0;
        int maxLineWidth = 0;

        std::string line;
        int lineCount = 0;
        for (size_t i = 0; i <= label.text.size(); ++i)
        {
            if (i == label.text.size() || label.text[i] == '\n')
            {
                if (!line.empty())
                {
                    int w = UIContext::Render().MeasureText(line.c_str(), label.size);
                    if (w > maxLineWidth)
                        maxLineWidth = w;
                }
                line.clear();
                lineCount++;
            }
            else
            {
                line += label.text[i];
            }
        }

        textWidth = maxLineWidth;
        int textHeight = lineCount * label.size;

        float x = bx;
        float y = by;

        switch (alignment)
        {
        case Center:
            x = bx + (bw - textWidth) / 2.0f;
            y = by + (bh - textHeight) / 2.0f;
            break;

        case Left:
            x = bx + paddingX;
            y = by + (bh - textHeight) / 2.0f;
            break;

        case Right:
            x = bx + bw - textWidth - paddingX;
            y = by + (bh - textHeight) / 2.0f;
            break;

        case Up:
            x = bx + (bw - textWidth) / 2.0f;
            y = by + paddingY;
            break;

        case Down:
            x = bx + (bw - textWidth) / 2.0f;
            y = by + bh - textHeight - paddingY;
            break;

        case LeftUp:
            x = bx + paddingX;
            y = by + paddingY;
            break;

        case LeftDown:
            x = bx + paddingX;
            y = by + bh - textHeight - paddingY;
            break;

        case RightUp:
            x = bx + bw - textWidth - paddingX;
            y = by + paddingY;
            break;

        case RightDown:
            x = bx + bw - textWidth - paddingX;
            y = by + bh - textHeight - paddingY;
            break;
        }

        label.SetPosition(Vector2D(x, y - bh * 0.08f));
    }
    UI_Rectangle triggerRect{};
    bool isSelected{};
    bool draw_isHovered{};
    bool draw_isSelected{};
};
