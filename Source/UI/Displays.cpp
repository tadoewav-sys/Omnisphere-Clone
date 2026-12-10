#include "UI/Displays.h"
#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>

namespace nexus::ui
{
namespace
{
float amplitudeToMeter(float sample)
{
    return juce::jlimit(0.0f, 1.0f, (juce::Decibels::gainToDecibels(sample, -48.0f) + 48.0f) / 48.0f);
}

void plotGrid(juce::Graphics& g, juce::Rectangle<float> plot)
{
    g.setColour(border.withAlpha(0.70f));
    for (int i = 1; i < 12; ++i)
        g.drawVerticalLine(juce::roundToInt(plot.getX() + plot.getWidth() * static_cast<float>(i) / 12.0f),
                           plot.getY(), plot.getBottom());

    for (int i = 1; i < 6; ++i)
        g.drawHorizontalLine(juce::roundToInt(plot.getY() + plot.getHeight() * static_cast<float>(i) / 6.0f),
                             plot.getX(), plot.getRight());
}
}

ScopeDisplay::ScopeDisplay()
{
    source.setToggleState(true, juce::dontSendNotification);
    source.onClick = [this]
    {
        showOutput = false;
        source.setToggleState(true, juce::dontSendNotification);
        output.setToggleState(false, juce::dontSendNotification);
        repaint();
    };
    output.onClick = [this]
    {
        showOutput = true;
        source.setToggleState(false, juce::dontSendNotification);
        output.setToggleState(true, juce::dontSendNotification);
        repaint();
    };
    source.setTooltip("Preview the selected oscillator shape.");
    output.setTooltip("View the most recent samples from the master output.");
    addAndMakeVisible(source);
    addAndMakeVisible(output);
    setTitle("Waveform");
}

void ScopeDisplay::update(dsp::Waveform shape, const AudioTelemetry& telemetry)
{
    const auto changed = shape != waveform;
    waveform = shape;
    if (showOutput)
        samples = telemetry.readScope();

    if (changed || showOutput)
        repaint();
}

void ScopeDisplay::resized()
{
    auto header = getLocalBounds().reduced(12, 8).removeFromTop(26);
    output.setBounds(header.removeFromRight(57));
    header.removeFromRight(5);
    source.setBounds(header.removeFromRight(57));
}

void ScopeDisplay::paint(juce::Graphics& g)
{
    auto outer = getLocalBounds();
    g.setColour(recessed);
    g.fillRoundedRectangle(outer.toFloat(), 8.0f);
    auto header = outer.removeFromTop(39).reduced(13, 0);
    drawCaption(g, "WAVEFORM", header.removeFromLeft(100));

    const auto plot = outer.reduced(13, 8).toFloat();
    plotGrid(g, plot);
    const auto width = plot.getWidth();
    const auto middle = plot.getCentreY();
    const auto height = plot.getHeight() * 0.44f;

    juce::Path trace;
    dsp::Oscillator preview;
    for (std::size_t i = 0; i < samples.size(); ++i)
    {
        const auto x = plot.getX() + width * static_cast<float>(i) / static_cast<float>(samples.size() - 1);
        const auto value = showOutput ? samples[i] : preview.next(waveform, 2.0, static_cast<double>(samples.size()));
        const auto y = middle - value * height;
        if (i == 0)
            trace.startNewSubPath(x, y);
        else
            trace.lineTo(x, y);
    }

    auto shade = trace;
    shade.lineTo(plot.getRight(), middle);
    shade.lineTo(plot.getX(), middle);
    shade.closeSubPath();
    g.setColour(accentDeep.withAlpha(0.16f));
    g.fillPath(shade);
    g.setColour(accent.withAlpha(0.17f));
    g.strokePath(trace, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved));
    g.setGradientFill(juce::ColourGradient(accentDeep.brighter(0.25f), plot.getBottomLeft(),
                                           accent, plot.getTopRight(), false));
    g.strokePath(trace, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved));
}

void EnvelopeDisplay::update(const dsp::Adsr& next)
{
    if (next.attack == settings.attack && next.decay == settings.decay
        && next.sustain == settings.sustain && next.release == settings.release)
        return;

    settings = next;
    repaint();
}

void EnvelopeDisplay::paint(juce::Graphics& g)
{
    const auto plot = getLocalBounds().toFloat().reduced(7.0f, 4.0f);
    const auto bottom = plot.getBottom();
    const auto start = plot.getX();
    const auto attack = 0.10f + std::sqrt(settings.attack);
    const auto decay = 0.10f + std::sqrt(settings.decay);
    const auto release = 0.10f + std::sqrt(settings.release);
    const auto segment = plot.getWidth() / (attack + decay + release + 0.8f);
    const auto attackX = start + attack * segment;
    const auto decayX = attackX + decay * segment;
    const auto releaseX = decayX + 0.8f * segment;
    const auto sustainY = bottom - settings.sustain * plot.getHeight();
    juce::Path path;
    path.startNewSubPath(start, bottom);
    path.lineTo(attackX, plot.getY());
    path.lineTo(decayX, sustainY);
    path.lineTo(releaseX, sustainY);
    path.lineTo(plot.getRight(), bottom);

    auto shade = path;
    shade.closeSubPath();
    g.setGradientFill(juce::ColourGradient(accentDeep.withAlpha(0.28f), plot.getTopLeft(),
                                           accentDeep.withAlpha(0.03f), plot.getBottomLeft(), false));
    g.fillPath(shade);
    g.setColour(accent.withAlpha(0.85f));
    g.strokePath(path, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved));
    for (const auto point : { juce::Point<float>(attackX, plot.getY()), { decayX, sustainY }, { releaseX, sustainY } })
        g.fillEllipse(point.x - 2.0f, point.y - 2.0f, 4.0f, 4.0f);
}

StereoMeter::StereoMeter()
{
    setTitle("Stereo output peak meter");
}

void StereoMeter::update(float peak)
{
    const auto next = std::max(amplitudeToMeter(peak), shown - 0.037f);
    if (next != shown)
    {
        shown = next;
        repaint();
    }
}

void StereoMeter::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().reduced(0, 2);
    auto labels = area.removeFromBottom(15);
    auto scale = area.removeFromRight(26);
    auto bars = area.reduced(3, 0).toFloat();
    labels.removeFromRight(26);
    const auto labelWidth = labels.getWidth() / 2;
    drawCaption(g, "L", labels.removeFromLeft(labelWidth), juce::Justification::centred);
    drawCaption(g, "R", labels, juce::Justification::centred);
    g.setFont(font(10.0f));
    g.setColour(muted);
    for (int step = 0; step <= 4; ++step)
    {
        const auto y = scale.getY() + (scale.getHeight() - 11) * step / 4;
        g.drawText(juce::String(-12 * step), scale.getX() + 3, y, scale.getWidth() - 3, 11, juce::Justification::centredLeft);
    }

    for (int i = 0; i < 2; ++i)
    {
        const auto barWidth = (bars.getWidth() + (i == 0 ? -4.0f : 0.0f)) / static_cast<float>(2 - i);
        const auto bar = bars.removeFromLeft(barWidth);
        bars.removeFromLeft(4.0f);
        g.setColour(recessed);
        g.fillRoundedRectangle(bar, 3.0f);
        if (shown > 0.0f)
        {
            g.setGradientFill(juce::ColourGradient(accent, bar.getTopLeft(), accentDeep, bar.getBottomLeft(), false));
            g.fillRoundedRectangle(bar.withTop(bar.getBottom() - shown * bar.getHeight()), 3.0f);
        }
    }
}
}
