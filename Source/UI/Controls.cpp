#include "UI/Controls.h"

#include <cmath>
#include <numbers>

namespace nexus::ui
{
Knob::Knob(Parameters& parameters, Parameter parameter, const juce::String& caption)
    : attachment(parameters.state(), Parameters::id(parameter), slider)
{
    label.setText(caption, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(font(13.0f));
    label.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(label);

    slider.setName(parameters.get(parameter).getName(64));
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setRotaryParameters(1.24f * std::numbers::pi_v<float>, 2.76f * std::numbers::pi_v<float>, true);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 74, 20);
    slider.setVelocityModeParameters(0.65, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
    slider.setTooltip("Drag to adjust. Shift-drag for fine control, double-click to reset, or click the value to type.");
    addAndMakeVisible(slider);
}

void Knob::resized()
{
    auto area = getLocalBounds();
    label.setBounds(area.removeFromBottom(19));
    slider.setBounds(area.withSizeKeepingCentre(juce::jmin(96, area.getWidth()), juce::jmin(109, area.getHeight())));
}

WaveformSelector::WaveformSelector(Parameters& parameters)
    : attachment(parameters.get(Parameter::waveform), [this](float value)
      {
          const auto selected = static_cast<std::size_t>(value);
          for (std::size_t i = 0; i < buttons.size(); ++i)
              buttons[i].setToggleState(i == selected, juce::dontSendNotification);
      })
{
    constexpr std::array names { "Sine", "Triangle", "Saw", "Square" };
    for (std::size_t i = 0; i < buttons.size(); ++i)
    {
        auto& button = buttons[i];
        button.setButtonText(names[i]);
        button.setTitle(juce::String(names[i]) + " oscillator");
        button.onClick = [this, i] { attachment.setValueAsCompleteGesture(static_cast<float>(i)); };
        addAndMakeVisible(button);
    }
    attachment.sendInitialUpdate();
}

void WaveformSelector::resized()
{
    auto area = getLocalBounds();
    constexpr int gap = 6;
    const auto width = (area.getWidth() - gap * (static_cast<int>(buttons.size()) - 1))
                       / static_cast<int>(buttons.size());
    for (auto& button : buttons)
    {
        button.setBounds(area.removeFromLeft(width));
        area.removeFromLeft(gap);
    }
}
}
