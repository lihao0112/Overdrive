#pragma once
#include "../Types/Vector2.hpp"
#include "UI_Color.hpp"
#include "UI_Context.hpp"
#include <string>

struct UI_Image
{
    int32_t id{-1};
    Vector2D position{};
    Vector2D size{};
    UI_Color tint{};
    float rotation = 0.0f;
    bool isBackground = true;
    bool hasImage = false;
    std::string path;

    UI_Image(const std::string &path, Vector2D imagePosition, Vector2D imageSize, UI_Color imageTint = UI_Color::White,
             float imageRotation = 0.0f)
        : position(imagePosition), size(imageSize), tint(imageTint), rotation(imageRotation)
    {
        this->path = path;
        if (path.size() != 0)
        {
            hasImage = true;
        }
        loaded = true;
        enabled = true;
        Update();
    }

    UI_Image() : loaded(false) {}

    ~UI_Image() { Unload(); }

    void Scale(float scale)
    {
        position *= scale;
        size *= scale;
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
    void Draw() const
    {
        if (!loaded || !enabled)
            return;
        if (hasImage)
        {
            UIContext::Render().DrawTextureHUD(path.c_str(), static_cast<int>(position.x_), static_cast<int>(position.y_),
                                               static_cast<int>(size.x_), static_cast<int>(size.y_));
        }
        else
        {
            UIContext::Render().DrawRectangleHUD(static_cast<int>(position.x_), static_cast<int>(position.y_),
                                                 static_cast<int>(size.x_), static_cast<int>(size.y_), displayColor);
        }
    }
    void Update()
    {
        displayColor = tint.ToRGBAInt();
        if (path.size() > 0)
        {
            hasImage = true;
        }
        else
        {
            hasImage = false;
        }
    }
    static UI_Image Template_Background(UI_Color tint = UI_Color::White)
    {
        Background.position = Vector2D(0, 0);
        Background.size = Vector2D(UIContext::Render().getReferenceWidth(), UIContext::Render().getReferenceHeight());
        Background.tint = tint;
        Background.enabled = true;
        Background.Update();
        return Background;
    }
    static UI_Image Template_Background_Image(const std::string &imagePath)
    {
        Background_Image.position = Vector2D(0, 0);
        Background_Image.size = Vector2D(UIContext::Render().getReferenceWidth(), UIContext::Render().getReferenceHeight());
        Background_Image.path = imagePath;
        Background_Image.enabled = true;
        Background_Image.Update();
        return Background_Image;
    }
    static UI_Image Template_Button(std::string imagePath, Vector2D position, Vector2D size = Vector2D(220, 40), UI_Color tint = UI_Color::Green)
    {
        Button.path = imagePath;
        Button.position = position;
        Button.size = size;
        Button.tint = tint;
        Button.enabled = true;
        Button.Update();
        return Button;
    }
    static UI_Image Template_Option_Button(Vector2D position, Vector2D size = Vector2D(100, 30), UI_Color tint = UI_Color::Gray)
    {
        Option_Button.position = position;
        Option_Button.size = size;
        Option_Button.tint = tint;
        Option_Button.enabled = true;
        Option_Button.Update();
        return Option_Button;
    }
    static UI_Image Template_TextField(Vector2D position, Vector2D size = Vector2D(150, 30), UI_Color tint = UI_Color::White)
    {
        TextField.position = position;
        TextField.size = size;
        TextField.tint = tint;
        TextField.enabled = true;
        TextField.Update();
        return TextField;
    }

  private:
    bool enabled, loaded = false;
    int displayColor{};
    void Unload()
    {
        if (loaded)
        {
            loaded = false;
        }
    }
    static UI_Image Background;
    static UI_Image Background_Image;
    static UI_Image Button;
    static UI_Image Option_Button;
    static UI_Image TextField;
};
