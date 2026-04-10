#pragma once
#include "UI_Color.hpp"
#include "UI_Image.hpp"
#include "UI_Rectangle.hpp"
#include "UI_Text.hpp"
#include "UI_Types.hpp"
#include <raylib.h>

struct UI_TextField
{
    int32_t id{-1};

    UI_Image background;
    UI_Image selector{};
    UI_Text label, defaultLabel;

    UI_Alignment alignment = Center;

    float paddingX = 0.0f;
    float paddingY = 0.0f;

    int charLimit{};

    bool allowOnlyNumbers{};

    bool enabled = true;
    bool isBackground = true;

    UI_TextField(const UI_Image &&background, const UI_Text &&defaultText, UI_Alignment align = Center, float padX = 0.0f,
                 float padY = 0.0f, UI_Color selectorColor = UI_Color::Black, int charLimit = 2098, int selectorWidth = 3,
                 int selectorHeightPercentage = 90)
        : background(background), alignment(align), paddingX(padX), paddingY(padY), charLimit(charLimit)
    {
        this->defaultLabel = defaultText;
        this->defaultLabel.Update();
        this->label = defaultText;
        this->label.text = "";
        this->label.Update();
        selector = UI_Image("", Vector2D(0, 0), Vector2D(selectorWidth, background.size.getY() * selectorHeightPercentage / 100.f),
                            selectorColor);

        Update();
    }

    UI_TextField() {}

    void Scale(float scale)
    {
        background.Scale(scale);
        defaultLabel.Scale(scale);
        selector.Scale(scale);
        label.Scale(scale);
        triggerRect.Scale(scale);
    }

    void SetPadding(float x, float y)
    {
        paddingX = x;
        paddingY = y;
        Update();
    }

    void SetAllowedChars(bool allowOnlyNumbers) { this->allowOnlyNumbers = allowOnlyNumbers; }

    void SetAlignment(UI_Alignment align)
    {
        alignment = align;
        Update();
    }
    bool IsHovered() const { return triggerRect.IsHovered(); }

    bool IsClicked() const { return triggerRect.IsClicked(); }

    bool IsSelected() const { return isSelected; }

    bool IsSubmitted()
    {
        if (isSubmitted)
        {
            isSubmitted = false;
            return true;
        }
        return false;
    }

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
        if (IsClicked())
        {
            Select();
            isSubmitted = false;
            selectorAnimState = true;
        }
        else if (IsSelected() && !IsHovered() && UIContext::Input().mouseButtonJustPressed(MOUSE_LEFT_BUTTON))
        {
            Unselect();
        }
        background.Draw();
        label.Draw();
        if (label.text.size() == 0)
        {
            defaultLabel.Draw();
        }
        if (IsSelected())
        {
            ListenToKeys();
            if (selectorAnimState)
            {
                UpdateSelector();
                selector.Draw();
            }
            selectorAnimCounter++;
            if (selectorAnimCounter > 30)
            {
                selectorAnimCounter = 0;
                selectorAnimState = !selectorAnimState;
            }
        }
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

        label.SetPosition(Vector2D(x + selector.size.getX() * 2, y));
        defaultLabel.SetPosition(label.GetPosition());
        selector.position.setX(background.position.getX());
        selector.position.setY(background.position.getY() +
                               (1 - selector.size.getY() / background.size.getY()) / 2.f * selector.size.getY());
    }
    void UpdateSelector()
    {
        if (label.text.size() == 0)
        {
            selector.position.setX(background.position.getX() + selector.size.getX() * 2);
        }
        else
        {
            selector.position.setX(background.position.getX() + selector.size.getX() * 2 +
                                   UIContext::Render().MeasureText(label.text, label.size));
        }
    }
    void ListenToKeys()
    {
        KeyCode key = UIContext::Input().getKeyDown();
        if (key == KEYCODE_BACKSPACE)
        {
            RemoveLetter();
            ticksPressed = 0;
        }
        if (key == KEYCODE_ENTER)
        {
            isSubmitted = true;
            Unselect();
            return;
        }
        bool backspacePressed = UIContext::Input().keyPressed(KEYCODE_BACKSPACE);
        if (backspacePressed)
        {
            ticksPressed++;
            if (ticksPressed > 15)
            {
                RemoveLetter();
                ticksPressed = 10;
            }
            return;
        }
        if (label.text.size() >= charLimit)
        {
            return;
        }
        std::string inputText = UIContext::Input().keyToString(key);
        if (inputText.size() > 0)
        {

            if (allowOnlyNumbers)
            {
                if (UIContext::Input().keyPressed(KEYCODE_LEFT_SHIFT) || UIContext::Input().keyPressed(KEYCODE_RIGHT_SHIFT) ||
                    UIContext::Input().keyPressed(KEYCODE_RIGHT_ALT))
                {
                    return;
                }
                switch (key)
                {
                case KEYCODE_PERIOD:
                case KEYCODE_COMMA:
                case KEYCODE_KP_DECIMAL:
                    if (label.text.find('.') != std::string::npos || label.text.find(',') != std::string::npos)
                    {
                        return;
                    }
                    break;
                case KEYCODE_0:
                case KEYCODE_1:
                case KEYCODE_2:
                case KEYCODE_3:
                case KEYCODE_4:
                case KEYCODE_5:
                case KEYCODE_6:
                case KEYCODE_7:
                case KEYCODE_8:
                case KEYCODE_9:
                case KEYCODE_KP_0:
                case KEYCODE_KP_1:
                case KEYCODE_KP_2:
                case KEYCODE_KP_3:
                case KEYCODE_KP_4:
                case KEYCODE_KP_5:
                case KEYCODE_KP_6:
                case KEYCODE_KP_7:
                case KEYCODE_KP_8:
                case KEYCODE_KP_9:
                    break;
                default:
                    return;
                    break;
                }
            }
            label.text += inputText;
            label.Update();
        }
    }
    void RemoveLetter()
    {
        if (!label.text.empty())
        {
            label.text.pop_back();
            label.Update();
        }
    }
    UI_Rectangle triggerRect{};
    bool isSelected{};
    bool isSubmitted{};
    bool selectorAnimState{};
    int selectorAnimCounter{};
    int ticksPressed{};
};
