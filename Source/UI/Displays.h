#pragma once

#include "Core/AudioTelemetry.h"
#include "Core/VoiceEngine.h"
#include "UI/Theme.h"

namespace nexus::ui
{
class ScopeDisplay final : public juce::Component
{
public:
    ScopeDisplay();
    void update(dsp::Waveform, const AudioTelemetry&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    juce::TextButton source { "Source" };
    juce::TextButton output { "Output" };
    AudioTelemetry::Scope samples {};
    dsp::Waveform waveform = dsp::Waveform::saw;
    bool showOutput = false;
};

class EnvelopeDisplay final : public juce::Component
{
public:
    void update(const dsp::Adsr&);
    void paint(juce::Graphics&) override;

private:
    dsp::Adsr settings;
};

class StereoMeter final : public juce::Component
{
public:
    StereoMeter();
    void update(float peak);
    void paint(juce::Graphics&) override;

private:
    float shown = 0.0f;
};
}
