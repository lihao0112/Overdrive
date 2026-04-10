#pragma once
#include "UI_Button.hpp"
#include "UI_Check.hpp"
#include "UI_Image.hpp"
#include "UI_Slider.hpp"
#include "UI_Text.hpp"
#include "UI_TextField.hpp"
#include <cstdint>
#include <map>

#include "UI_Context.hpp"

struct UI
{
    static void Init(SYS::RenderSystem &renderSystem, SYS::InputSystem &inputSystem)
    {
        UIContext::Bind(renderSystem, inputSystem);
        idIterator = -1;

        groups = {};
        texts = {};
        images = {};
        buttons = {};
        checks = {};
        sliders = {};
        textFields = {};
        SetNewScreenSize();
    }
    static void RenderTexts(bool drawBackground = true)
    {
        for (auto it = texts.begin(); it != texts.end(); ++it)
        {
            if (it->second.isBackground == drawBackground)
            {
                it->second.Draw();
            }
        }
    }

    static void RenderImages(bool drawBackground = true)
    {
        for (auto it = images.begin(); it != images.end(); ++it)
        {
            if (it->second.isBackground == drawBackground)
            {
                it->second.Draw();
            }
        }
    }

    static void RenderButtons(bool drawBackground = true)
    {
        for (auto it = buttons.begin(); it != buttons.end(); ++it)
        {
            if (it->second.isBackground == drawBackground)
            {
                it->second.Draw();
            }
        }
    }

    static void RenderChecks(bool drawBackground = true)
    {
        for (auto it = checks.begin(); it != checks.end(); ++it)
        {
            if (it->second.isBackground == drawBackground)
            {
                it->second.Draw();
            }
        }
    }

    static void RenderSliders(bool drawBackground = true)
    {
        for (auto it = sliders.begin(); it != sliders.end(); ++it)
        {
            if (it->second.isBackground == drawBackground)
            {
                it->second.Draw();
            }
        }
    }

    static void RenderTextFields(bool drawBackground = true)
    {
        for (auto it = textFields.begin(); it != textFields.end(); ++it)
        {
            if (it->second.isBackground == drawBackground)
            {
                it->second.Draw();
            }
        }
    }
    static void Render()
    {
        RenderImages();
        RenderButtons();
        RenderSliders();
        RenderTextFields();
        RenderChecks();
        RenderTexts();
        RenderImages(false);
        RenderButtons(false);
        RenderSliders(false);
        RenderTextFields(false);
        RenderChecks(false);
        RenderTexts(false);
    }
    static void Clear()
    {
        idIterator = -1;
        groups.clear();
        texts.clear();
        images.clear();
        buttons.clear();
        checks.clear();
        sliders.clear();
        textFields.clear();
        //UI_Button::ResetUniformWidth();
    }
    static void ClearGroup(int groupId)
    {
        for (auto it = groups.begin(); it != groups.end();)
        {
            if (it->second.id != groupId)
            {
                ++it;
                continue;
            }

            auto key = it->first;

            switch (it->second.type)
            {
            case UIElementType::Text:
                texts.erase(key);
                break;
            case UIElementType::Image:
                images.erase(key);
                break;
            case UIElementType::Button:
                buttons.erase(key);
                break;
            case UIElementType::Check:
                checks.erase(key);
                break;
            case UIElementType::Slider:
                sliders.erase(key);
                break;
            case UIElementType::TextField:
                textFields.erase(key);
                break;
            }
            it = groups.erase(it);
        }
    }
    static void ClearAllGroups()
    {
        for (auto &[key, group] : groups)
        {
            switch (group.type)
            {
            case UIElementType::Text:
                texts.erase(key);
                break;
            case UIElementType::Image:
                images.erase(key);
                break;
            case UIElementType::Button:
                buttons.erase(key);
                break;
            case UIElementType::Check:
                checks.erase(key);
                break;
            case UIElementType::Slider:
                sliders.erase(key);
                break;
            case UIElementType::TextField:
                textFields.erase(key);
                break;
            }
        }
        groups.clear();
    }
    static void HideGroup(int groupId)
    {
        for (auto &[key, group] : groups)
        {
            if (group.id != groupId)
            {
                continue;
            }
            switch (group.type)
            {
            case UIElementType::Text:
                texts[key].Disable();
                break;
            case UIElementType::Image:
                images[key].Disable();
                break;
            case UIElementType::Button:
                buttons[key].Disable();
                break;
            case UIElementType::Check:
                checks[key].Disable();
                break;
            case UIElementType::Slider:
                sliders[key].Disable();
                break;
            case UIElementType::TextField:
                textFields[key].Disable();
                break;
            }
        }
    }
    static void HideAllGroups()
    {
        for (auto &[key, group] : groups)
        {
            switch (group.type)
            {
            case UIElementType::Text:
                texts[key].Disable();
                break;
            case UIElementType::Image:
                images[key].Disable();
                break;
            case UIElementType::Button:
                buttons[key].Disable();
                break;
            case UIElementType::Check:
                checks[key].Disable();
                break;
            case UIElementType::Slider:
                sliders[key].Disable();
                break;
            case UIElementType::TextField:
                textFields[key].Disable();
                break;
            }
        }
    }
    static void ShowGroup(int groupId)
    {
        for (auto &[key, group] : groups)
        {
            if (group.id != groupId)
            {
                continue;
            }
            switch (group.type)
            {
            case UIElementType::Text:
                texts[key].Enable();
                break;
            case UIElementType::Image:
                images[key].Enable();
                break;
            case UIElementType::Button:
                buttons[key].Enable();
                break;
            case UIElementType::Check:
                checks[key].Enable();
                break;
            case UIElementType::Slider:
                sliders[key].Enable();
                break;
            case UIElementType::TextField:
                textFields[key].Enable();
                break;
            }
        }
    }
    static int32_t AddText(UI_Text text, int groupId = -1, bool isBackground = true)
    {
        idIterator++;
        text.id = idIterator;
        text.isBackground = isBackground;
        text.Scale(scaleMultiplier);
        texts[idIterator] = text;
        if (groupId != -1)
        {
            groups[idIterator] = {groupId, UIElementType::Text};
        }
        return idIterator;
    }
    static int32_t AddImage(UI_Image image, int groupId = -1, bool isBackground = true)
    {
        idIterator++;
        image.id = idIterator;
        image.isBackground = isBackground;
        image.Scale(scaleMultiplier);
        images[idIterator] = image;

        if (groupId != -1)
        {
            groups[idIterator] = {groupId, UIElementType::Image};
        }
        return idIterator;
    }
    static int32_t AddButton(UI_Button button, int groupId = -1, bool isBackground = true)
    {
        idIterator++;
        button.id = idIterator;
        button.isBackground = isBackground;
        button.Scale(scaleMultiplier);
        buttons[idIterator] = button;
        if (groupId != -1)
        {
            groups[idIterator] = {groupId, UIElementType::Button};
        }
        return idIterator;
    }
    static int32_t AddCheck(UI_Check check, int groupId = -1, bool isBackground = true)
    {
        idIterator++;
        check.id = idIterator;
        check.isBackground = isBackground;
        check.Scale(scaleMultiplier);
        checks[idIterator] = check;
        if (groupId != -1)
        {
            groups[idIterator] = {groupId, UIElementType::Check};
        }
        return idIterator;
    }
    static int32_t AddSlider(UI_Slider slider, int groupId = -1, bool isBackground = true)
    {
        idIterator++;
        slider.id = idIterator;
        slider.isBackground = isBackground;
        slider.Scale(scaleMultiplier);
        sliders[idIterator] = slider;
        if (groupId != -1)
        {
            groups[idIterator] = {groupId, UIElementType::Slider};
        }
        return idIterator;
    }
    static int32_t AddTextField(UI_TextField textField, int groupId = -1, bool isBackground = true)
    {
        idIterator++;
        textField.id = idIterator;
        textField.isBackground = isBackground;
        textField.Scale(scaleMultiplier);
        textFields[idIterator] = textField;
        if (groupId != -1)
        {
            groups[idIterator] = {groupId, UIElementType::TextField};
        }
        return idIterator;
    }
    static UI_Text &GetText(int32_t id) { return texts[id]; }
    static UI_Image &GetImage(int32_t id) { return images[id]; }
    static UI_Button &GetButton(int32_t id) { return buttons[id]; }
    static UI_Check &GetCheck(int32_t id) { return checks[id]; }
    static UI_Slider &GetSlider(int32_t id) { return sliders[id]; }
    static UI_TextField &GetTextField(int32_t id) { return textFields[id]; }

    static void SetNewScreenSize()
    {
        float previousScale = scaleMultiplier;

        scaleMultiplier = UIContext::Render().getScale();

        if (previousScale == 0.0f)
            previousScale = 1.0f;

        float scaleFactor = scaleMultiplier / previousScale;

        ReloadScale(scaleFactor);
    }
    static void ReloadScale(float scaleFactor)
    {
        for (auto &[_, button] : buttons)
            button.Scale(scaleFactor);

        for (auto &[_, text] : texts)
            text.Scale(scaleFactor);

        for (auto &[_, image] : images)
            image.Scale(scaleFactor);

        for (auto &[_, check] : checks)
            check.Scale(scaleFactor);

        for (auto &[_, slider] : sliders)
            slider.Scale(scaleFactor);

        for (auto &[_, textField] : textFields)
            textField.Scale(scaleFactor);
    }

  private:
    enum UIElementType
    {
        Text,
        Image,
        Button,
        Check,
        Slider,
        TextField,
    };
    struct UIGroup
    {
        int32_t id;
        UIElementType type;
    };
    inline static std::map<int32_t, UIGroup> groups;
    inline static std::map<int32_t, UI_Text> texts;
    inline static std::map<int32_t, UI_Image> images;
    inline static std::map<int32_t, UI_Button> buttons;
    inline static std::map<int32_t, UI_Check> checks;
    inline static std::map<int32_t, UI_Slider> sliders;
    inline static std::map<int32_t, UI_TextField> textFields;
    inline static int32_t idIterator;
    inline static float scaleMultiplier{};
};
