#pragma once

#include "PluginProcessor.h"
#include "UI/Controls.h"
#include "UI/Displays.h"
#include "UI/Keyboard.h"

namespace nexus
{
class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor(PluginProcessor&);
    ~PluginEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    PluginProcessor& processor;
    ui::Theme theme;
    ui::WaveformSelector waveform;
    ui::Knob transpose, fine, attack, decay, sustain, release, cutoff, resonance, master;
    ui::ScopeDisplay scope;
    ui::EnvelopeDisplay envelope;
    ui::StereoMeter meter;
    ui::Keyboard keyboard;
    juce::TooltipWindow tooltips;

    juce::Rectangle<int> header, sourcePanel, ampPanel, filterPanel, masterPanel, keysPanel;
    int activeVoices = 0;
};
}
