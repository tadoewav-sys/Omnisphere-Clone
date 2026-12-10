#pragma once

#include "DSP/Envelope.h"
#include "DSP/LowPass.h"
#include "DSP/Oscillator.h"

#include <array>
#include <cstdint>
#include <limits>

namespace nexus
{
struct VoiceSettings
{
    dsp::Waveform waveform = dsp::Waveform::saw;
    float transpose = 0.0f;
    float fineCents = 0.0f;
    dsp::Adsr amplitude;
    float cutoffHz = 3200.0f;
    float resonance = 0.18f;
    float masterDecibels = -9.0f;
};

class VoiceEngine
{
public:
    static constexpr int maxVoices = 16;
    static constexpr int previewChannel = 16;

    void prepare(double newSampleRate, const VoiceSettings&) noexcept;
    void reset() noexcept;
    void setSettings(const VoiceSettings&) noexcept;
    void noteOn(int channel, int note, float velocity) noexcept;
    void noteOff(int channel, int note) noexcept;
    void setPitchBend(int channel, int value) noexcept;
    void controlChange(int channel, int controller, int value) noexcept;
    [[nodiscard]] float nextSample() noexcept;
    [[nodiscard]] int activeVoiceCount() const noexcept;

private:
    struct Ramp
    {
        void reset(float value) noexcept;
        void setTarget(float value, int samples) noexcept;
        float next() noexcept;

        float current = 0.0f;
        float target = 0.0f;
        float increment = 0.0f;
        int remaining = 0;
    };

    struct Voice
    {
        dsp::Oscillator oscillator;
        dsp::Envelope envelope;
        dsp::LowPass filter;
        int channel = 0;
        int note = 0;
        bool held = false;
        std::uint64_t age = 0;
        double frequency = 0.0;
        float velocityGain = 0.0f;
        float last = 0.0f;
        float stealTail = 0.0f;
        int tailRemaining = 0;
    };

    struct Channel
    {
        bool sustain = false;
        Ramp bend;
        double pitchRatio = 1.0;
    };

    Voice& chooseVoice() noexcept;
    void releaseSustained(int channel) noexcept;

    double sampleRate = 48000.0;
    int smoothingSamples = 576;
    int stealSamples = 144;
    VoiceSettings settings;
    std::array<Voice, maxVoices> voices;
    std::array<Channel, previewChannel + 1> channels;
    std::array<std::array<std::uint16_t, 128>, previewChannel + 1> stolenHeldNotes {};
    std::uint64_t age = 0;
    Ramp tuning, cutoff, resonance, gain;
    float appliedCutoff = 0.0f;
    float appliedResonance = 0.0f;
    float lastGainDb = std::numeric_limits<float>::quiet_NaN();
    float appliedTuning = std::numeric_limits<float>::quiet_NaN();
    double tuningRatio = 1.0;
    dsp::LowPassCoefficients coefficients;
};
}
