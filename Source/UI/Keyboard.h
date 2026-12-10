#pragma once

#include "UI/Theme.h"
#include <functional>

namespace nexus::ui
{
class Keyboard final : public juce::Component
{
public:
    explicit Keyboard(std::function<void(int, bool)>);
    ~Keyboard() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void visibilityChanged() override;

private:
    [[nodiscard]] juce::Rectangle<float> keyBounds(int note) const noexcept;
    [[nodiscard]] int findNote(juce::Point<float>) const noexcept;
    void play(int note);

    std::function<void(int, bool)> callback;
    int heldNote = -1;
};
}
