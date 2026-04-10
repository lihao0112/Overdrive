#pragma once
#include "UI_Image.hpp"
#include "UI_Rectangle.hpp"
#include "UI_Text.hpp"

struct UI_Slider
{
    int32_t id{-1};

    UI_Image background, knot, valueTextBackground;
    UI_Text valueText;
    int valueRange;
    int valueSteps;

    bool enabled = true;
    bool isBackground = true;

    UI_Slider(const UI_Image &&sliderBackground, const UI_Image &&sliderKnot, const UI_Image &&sliderValueTextBackground,
              const UI_Text &&sliderValueText, int valueRange = 100, int valueSteps = 20)
        : background(sliderBackground), knot(sliderKnot), valueTextBackground(sliderValueTextBackground), valueText(sliderValueText),
          valueRange(valueRange), valueSteps(valueSteps)
    {
        Update();
    }

    UI_Slider() {}

    void Scale(float scale) {}

    bool IsHovered() const { return triggerRect.IsHovered(); }

    bool IsClicked() const { return triggerRect.IsClicked(); }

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
    void SetValue(float value, bool isNormalized = false)
    {
        if (isNormalized)
        {
            this->value = value;
            return;
        }
        if (value < 0)
        {
            this->value = 0;
            return;
        }
        if (value > valueRange)
        {
            this->value = valueRange;
            return;
        }
        this->value = value / valueRange;
    }
    int GetValue() { return (static_cast<int>(value * valueRange) / valueSteps) * valueSteps; }
    float GetNormalizedValue() { return GetValue() / static_cast<float>(valueRange); }
    void Draw()
    {
        if (!enabled)
            return;
        background.Draw();
        knot.Draw();
        valueTextBackground.Draw();
        valueText.Draw();
        if (!IsClicked() && UIContext::Input().mouseButtonJustPressed(0))
        {
            isSelected = false;
        }
        if (IsClicked())
        {
            isSelected = !isSelected;
        }
        if (isSelected)
        {
            float mouseX = UIContext::Input().mouseX();
            if (mouseX < minRange)
            {
                value = 0;
            }
            else if (mouseX > maxRange)
            {
                value = 1;
            }
            else
            {
                value = (mouseX - minRange) / (maxRange - minRange);
            }
            Update();
        }
    }

  private:
    void Update()
    {
        minRange = background.position.getX();
        maxRange = minRange + background.size.getX() - knot.size.getX();
        knot.position.setX(lerp(minRange, maxRange, GetNormalizedValue()));
        knot.position.setY(background.position.getY());
        float bx = knot.position.x_;
        float by = knot.position.y_;
        float bw = knot.size.x_;
        float bh = knot.size.y_;
        triggerRect = {bx, by, bw, bh};
    }
    float lerp(float a, float b, float t) { return a + (b - a) * t; }
    UI_Rectangle triggerRect{};
    bool isSelected{};
    float minRange{}, maxRange{};
    float value{};
};
