#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace nexus::ui
{
inline const juce::Colour background { 0xff10141c };
inline const juce::Colour panel { 0xff181f2a };
inline const juce::Colour recessed { 0xff101923 };
inline const juce::Colour border { 0xff2b384a };
inline const juce::Colour text { 0xffedf4fc };
inline const juce::Colour muted { 0xff9badc2 };
inline const juce::Colour accent { 0xff69d9ff };
inline const juce::Colour accentDeep { 0xff3189ea };

juce::Font font(float points, bool bold = false);
void paintPanel(juce::Graphics&, juce::Rectangle<int>);
void drawCaption(juce::Graphics&, const juce::String&, juce::Rectangle<int>,
                 juce::Justification = juce::Justification::centredLeft);

class Theme final : public juce::LookAndFeel_V4
{
public:
    Theme();
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height, float position,
                          float startAngle, float endAngle, juce::Slider&) override;
    juce::Label* createSliderTextBox(juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
};
}
