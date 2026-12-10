#pragma once

#include "Core/Parameters.h"
#include "UI/Theme.h"

namespace nexus::ui
{
class Knob final : public juce::Component
{
public:
    Knob(Parameters&, Parameter, const juce::String& caption);
    void resized() override;

private:
    juce::Label label;
    juce::Slider slider;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

class WaveformSelector final : public juce::Component
{
public:
    explicit WaveformSelector(Parameters&);
    void resized() override;

private:
    std::array<juce::TextButton, 4> buttons;
    juce::ParameterAttachment attachment;
};
}
