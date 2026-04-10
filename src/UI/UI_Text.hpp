#pragma once
#include "../Types/Vector2.hpp"
#include "UI_Color.hpp"
#include "UI_Context.hpp"
#include "UI_Types.hpp"
#include <cstdint>
#include <string>

struct UI_Text
{
    int32_t id{-1};

    std::string text{};
    UI_Text_Font font{};
    UI_Text_Mode mode{};
    uint32_t size{};
    bool isBackground = true;

  private:
    Vector2D position{};

  public:
    UI_Color color{};
    UI_Text(const std::string &text, Vector2D position, uint32_t size = 20, UI_Color color = UI_Color::White,
            UI_Text_Mode mode = Default, UI_Text_Font font = Standard, bool inverted = false)
    {
        this->text = text;
        this->position = position;
        this->size = size;
        this->color = color;
        this->mode = mode;
        this->font = font;
        this->inverted = inverted;
        enabled = true;
        Update();
    }
    UI_Text() {};

    void Scale(float scale)
    {
        position *= scale;
        size *= scale;
        Update();
    }

    bool IsEnabled() { return enabled; }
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
    void Style(bool bold, bool cursive = false)
    {
        this->bold = bold;
        this->cursive = cursive;
        Update();
    }
    void Mode(UI_Text_Mode mode)
    {
        this->mode = mode;
        Update();
    }
    void Draw() const
    {
        if (enabled)
        {
            UIContext::Render().DrawTextHUD(displayText.c_str(), static_cast<int>(displayPosition.getX()),
                                            static_cast<int>(displayPosition.getY()), static_cast<int>(size), displayColor);
        }
    }

  private:
    std::string displayText{};
    Vector2D displayPosition{};
    int displayColor{};
    bool enabled, bold, cursive, inverted;

  public:
    void SetPosition(const Vector2D &newPosition)
    {
        position.set(newPosition.getX(), newPosition.getY());
        if (!inverted)
        {
            displayPosition.set(position.getX(), position.getY());
        }
        else
        {
            int textWidth = UIContext::Render().MeasureText(displayText, size);
            displayPosition.set(position.getX() - textWidth, position.getY());
        }
    }
    const Vector2D &GetPosition() { return position; }
    void Update()
    {
        std::string updatedText{};
        switch (mode)
        {
        case Default:
            updatedText = text;
            break;
        case Uppercase:
            for (int i = 0; i < text.size(); i++)
            {
                updatedText += static_cast<char>(std::toupper(text[i]));
            }
            break;
        case Lowercase:
            for (int i = 0; i < text.size(); i++)
            {
                updatedText += static_cast<char>(std::tolower(text[i]));
            }
            break;
        case FirstUppercase:
            for (int i = 0; i < text.size(); i++)
            {
                if (i == 0 || text[i - 1] == ' ')
                {
                    updatedText += static_cast<char>(std::toupper(text[i]));
                }
                else
                {
                    updatedText += static_cast<char>(std::tolower(text[i]));
                }
            }
            break;
        }
        displayText = updatedText.c_str();
        displayColor = color.ToRGBAInt();
        if (!inverted)
        {
            displayPosition.set(position.getX(), position.getY());
        }
        else
        {
            int textWidth = UIContext::Render().MeasureText(displayText, size);
            displayPosition.set(position.getX() - textWidth, position.getY());
        }
    }
};
