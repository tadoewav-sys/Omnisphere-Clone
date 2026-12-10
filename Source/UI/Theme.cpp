#include "UI/Theme.h"

namespace nexus::ui
{
juce::Font font(float points, bool bold)
{
    return juce::Font(juce::FontOptions(points, bold ? juce::Font::bold : juce::Font::plain));
}

void paintPanel(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    const auto rectangle = bounds.toFloat().reduced(0.5f);
    g.setColour(panel);
    g.fillRoundedRectangle(rectangle, 12.0f);
    g.setColour(border);
    g.drawRoundedRectangle(rectangle, 12.0f, 1.0f);
}

void drawCaption(juce::Graphics& g, const juce::String& name, juce::Rectangle<int> bounds,
                 juce::Justification justification)
{
    g.setFont(font(12.0f, true).withExtraKerningFactor(0.065f));
    g.setColour(muted);
    g.drawText(name, bounds, justification);
}

Theme::Theme()
{
    setColour(juce::Slider::textBoxTextColourId, text);
    setColour(juce::Slider::textBoxBackgroundColourId, recessed);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId, muted);
    setColour(juce::TextEditor::backgroundColourId, recessed);
    setColour(juce::TextEditor::textColourId, text);
    setColour(juce::TextEditor::highlightColourId, accentDeep);
    setColour(juce::TooltipWindow::backgroundColourId, recessed);
    setColour(juce::TooltipWindow::textColourId, text);
    setColour(juce::TooltipWindow::outlineColourId, border);
    setColour(juce::ResizableWindow::backgroundColourId, background);
}

void Theme::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float position,
                            float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height));
    const auto diameter = juce::jmin(76.0f, juce::jmin(bounds.getWidth(), bounds.getHeight()) - 7.0f);
    if (diameter <= 12.0f)
        return;

    const auto centre = bounds.getCentre();
    const auto radius = diameter * 0.5f;
    const auto angle = juce::jmap(position, startAngle, endAngle);
    const auto body = bounds.withSizeKeepingCentre(diameter - 14.0f, diameter - 14.0f);

    juce::Path track;
    track.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour(border);
    g.strokePath(track, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (position > 0.0f)
    {
        juce::Path fill;
        fill.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
        g.setGradientFill(juce::ColourGradient(accentDeep, bounds.getBottomLeft(), accent,
                                               bounds.getTopRight(), false));
        g.strokePath(fill, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const auto top = slider.isMouseOverOrDragging() ? juce::Colour(0xff34455a) : juce::Colour(0xff283749);
    g.setGradientFill(juce::ColourGradient(top, body.getTopLeft(), recessed, body.getBottomRight(), false));
    g.fillEllipse(body);
    g.setColour(border.brighter(0.15f));
    g.drawEllipse(body, 1.0f);

    const juce::Point<float> direction { std::sin(angle), -std::cos(angle) };
    g.setColour(accent);
    g.drawLine({ centre + direction * (radius - 19.0f), centre + direction * (radius - 10.0f) }, 2.25f);
}

juce::Label* Theme::createSliderTextBox(juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox(slider);
    label->setFont(font(13.0f, true));
    label->setColour(juce::Label::textColourId, text);
    label->setColour(juce::Label::backgroundColourId, recessed);
    label->setColour(juce::Label::outlineColourId, border);
    return label;
}

void Theme::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                 bool highlighted, bool down)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const auto selected = button.getToggleState();
    const auto fill = selected ? juce::Colour(0xff203e53) : recessed;
    g.setColour(fill.brighter(down ? 0.22f : highlighted ? 0.1f : 0.0f));
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(selected || button.hasKeyboardFocus(false) ? accent.withAlpha(0.75f) : border);
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
}

void Theme::drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    g.setColour(button.getToggleState() ? accent : text);
    g.setFont(font(13.0f, true));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(4, 0),
                     juce::Justification::centred, 1);
}
}
