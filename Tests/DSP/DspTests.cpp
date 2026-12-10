#include "Core/VoiceEngine.h"

#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string_view>

namespace
{
using namespace nexus;
using namespace nexus::dsp;

void check(bool condition, std::string_view problem)
{
    if (!condition)
        throw std::runtime_error(std::string(problem));
}

void oscillatorBoundsAndFrequency()
{
    for (const auto rate : { 44100.0, 48000.0, 96000.0 })
        for (const auto shape : { Waveform::sine, Waveform::triangle, Waveform::saw, Waveform::square })
            for (const auto frequency : { 55.0, 440.0, 1760.0, 11000.0 })
            {
                Oscillator oscillator;
                int firstCrossing = -1;
                int lastCrossing = -1;
                int crossings = 0;
                float previous = 0.0f;

                for (int i = 0; i < static_cast<int>(rate / 2); ++i)
                {
                    const auto value = oscillator.next(shape, frequency, rate);
                    check(std::isfinite(value) && std::abs(value) <= 1.001f, "oscillator output outside unit range");
                    if (previous < 0.0f && value >= 0.0f)
                    {
                        if (firstCrossing == -1)
                            firstCrossing = i;
                        lastCrossing = i;
                        ++crossings;
                    }
                    previous = value;
                }
                check(crossings > 2, "missing oscillator cycles");
                const auto measured = rate * (crossings - 1) / (lastCrossing - firstCrossing);
                check(std::abs(measured - frequency) < frequency * 0.002, "oscillator pitch drift");
            }
}

void antialiasing()
{
    constexpr double rate = 48000.0;
    constexpr double frequency = 9000.0;
    constexpr double aliasFrequency = 21000.0;
    constexpr int period = 4800;

    for (const auto shape : { Waveform::saw, Waveform::square })
    {
        Oscillator oscillator;
        double naiveSine = 0.0, naiveCosine = 0.0, correctedSine = 0.0, correctedCosine = 0.0;
        for (int i = 0; i < period; ++i)
        {
            const auto phase = (i * 3 % 16) / 16.0;
            const auto naive = shape == Waveform::saw ? 2.0 * phase - 1.0 : (phase < 0.5 ? 1.0 : -1.0);
            const auto corrected = oscillator.next(shape, frequency, rate);
            const auto aliasPhase = 2.0 * std::numbers::pi * i * aliasFrequency / rate;
            naiveSine += naive * std::sin(aliasPhase);
            naiveCosine += naive * std::cos(aliasPhase);
            correctedSine += corrected * std::sin(aliasPhase);
            correctedCosine += corrected * std::cos(aliasPhase);
        }

        check(std::hypot(correctedSine, correctedCosine) < 0.5 * std::hypot(naiveSine, naiveCosine),
              "PolyBLEP failed to reduce the folded third harmonic");
    }
}

void envelopeTiming()
{
    const Adsr controls { 0.010f, 0.020f, 0.5f, 0.030f };
    for (const auto rate : { 44100.0, 48000.0, 96000.0 })
    {
        Envelope envelope;
        envelope.noteOn(controls, rate);
        for (int i = 0; i < std::lround(controls.attack * rate); ++i)
            (void) envelope.next(controls, rate);
        check(envelope.level() == 1.0f, "attack reached peak at the wrong time");
        check(envelope.next(controls, rate) < 1.0f, "decay did not follow attack");
        for (int i = 1; i < std::lround(controls.decay * rate); ++i)
            (void) envelope.next(controls, rate);
        check(envelope.level() == 0.5f, "decay ended at the wrong level");

        envelope.noteOff(controls, rate);
        for (int i = 0; i < std::lround(controls.release * rate) - 1; ++i)
            (void) envelope.next(controls, rate);
        check(envelope.active() && envelope.level() > 0.0f, "release ended early");
        check(envelope.next(controls, rate) == 0.0f && !envelope.active(), "release did not end on time");
    }
}

void filterResponseAndStability()
{
    for (const auto rate : { 8000.0, 44100.0, 48000.0, 192000.0 })
    {
        LowPass filter;
        auto coefficients = LowPassCoefficients::calculate(400.0f, 0.0f, rate);
        double power = 0.0;
        for (int i = 0; i < 4000; ++i)
        {
            const auto input = static_cast<float>(std::sin(2.0 * std::numbers::pi * 3000.0 * i / rate));
            const auto output = filter.next(input, coefficients);
            if (i > 1000)
                power += output * output;
        }
        check(power / 2999.0 < 0.012, "low-pass failed to attenuate a high tone");

        filter.reset();
        for (int i = 0; i < 42000; ++i)
        {
            coefficients = LowPassCoefficients::calculate(i % 2 == 0 ? 20.0f : 20000.0f,
                                                          static_cast<float>(i % 219) / 218.0f, rate);
            const auto output = filter.next(i % 23 == 0 ? 1.0f : 0.0f, coefficients);
            check(std::isfinite(output) && std::abs(output) < 16.0f, "rapid cutoff/resonance changes destabilised filter");
        }
    }
}

float render(VoiceEngine& engine, int length)
{
    auto peak = 0.0f;
    for (int i = 0; i < length; ++i)
    {
        const auto sample = engine.nextSample();
        check(std::isfinite(sample) && std::abs(sample) < 1.0f, "voice mix exceeded safe output range");
        peak = std::max(peak, std::abs(sample));
    }
    return peak;
}

void voiceStealingAndMidi()
{
    VoiceEngine engine;
    VoiceSettings settings;
    settings.amplitude = { 0.001f, 0.002f, 1.0f, 0.005f };
    engine.prepare(48000.0, settings);

    engine.controlChange(0, 64, 127);
    engine.noteOn(0, 60, 1.0f);
    engine.noteOff(0, 60);
    check(render(engine, 1000) > 0.02f && engine.activeVoiceCount() == 1, "sustain did not hold note");
    engine.controlChange(1, 64, 0);
    check(render(engine, 1000) > 0.02f, "another channel changed sustain");
    engine.controlChange(0, 64, 0);
    (void) render(engine, 240);
    check(engine.activeVoiceCount() == 0 && render(engine, 64) == 0.0f, "sustain release left a hanging note");

    for (int note = 40; note < 56; ++note)
        engine.noteOn(0, note, 0.65f);

    (void) render(engine, 672);
    const auto before = engine.nextSample();
    engine.noteOn(0, 40, 0.65f);
    const auto after = engine.nextSample();
    check(std::abs(after - before) < 0.18f, "large discontinuity during voice stealing");
    check(engine.activeVoiceCount() == VoiceEngine::maxVoices, "note stealing changed pool size");
    engine.noteOff(0, 40);
    (void) render(engine, 300);
    check(engine.activeVoiceCount() == VoiceEngine::maxVoices, "stolen note-off released the newer duplicate");
    engine.noteOff(0, 40);
    (void) render(engine, 300);
    check(engine.activeVoiceCount() == VoiceEngine::maxVoices - 1, "retriggered note did not release");

    engine.noteOff(0, 41);
    engine.noteOn(1, 72, 0.4f);
    engine.noteOn(1, 74, 0.6f);
    (void) render(engine, 300);
    check(engine.activeVoiceCount() == VoiceEngine::maxVoices, "released voice was not preferred for stealing");
    engine.controlChange(0, 120, 0);
    check(engine.activeVoiceCount() == 2, "all sound off affected another MIDI channel");
    engine.controlChange(1, 123, 0);
    (void) render(engine, 300);
    check(engine.activeVoiceCount() == 0, "all notes off left held voices");
}

void pitchAndExtremes()
{
    VoiceEngine engine;
    VoiceSettings settings;
    settings.waveform = Waveform::sine;
    settings.transpose = 12.0f;
    settings.fineCents = 100.0f;
    settings.amplitude.sustain = 1.0f;
    engine.prepare(48000.0, settings);
    engine.noteOn(0, 69, 1.0f);
    engine.setPitchBend(0, 16383);
    (void) render(engine, 2400);

    int cycles = 0;
    float previous = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        const auto sample = engine.nextSample();
        if (previous < 0.0f && sample >= 0.0f)
            ++cycles;
        previous = sample;
    }
    const auto expected = 440 * std::exp2(15.0 / 12.0);
    check(std::abs(cycles - expected) < 2.0, "transpose, fine tuning, or MIDI bend was incorrect");

    for (const auto rate : { 8000.0, 44100.0, 96000.0, 192000.0 })
    {
        settings = {};
        settings.cutoffHz = 20000.0f;
        settings.resonance = 1.0f;
        settings.masterDecibels = 6.0f;
        engine.prepare(rate, settings);
        for (int i = 0; i < 96; ++i)
            engine.noteOn(0, 127 - i % 20, 1.0f);
        (void) render(engine, 2048);
        settings.cutoffHz = std::numeric_limits<float>::quiet_NaN();
        settings.masterDecibels = std::numeric_limits<float>::infinity();
        engine.setSettings(settings);
        (void) render(engine, 2048);
        engine.reset();
        check(render(engine, 64) == 0.0f, "reset leaked a previous voice");
    }
}
}

int main()
{
    try
    {
        const std::array cases {
            std::pair { "Oscillator frequency and output bounds", &oscillatorBoundsAndFrequency },
            std::pair { "Oscillator alias reduction", &antialiasing },
            std::pair { "ADSR timing", &envelopeTiming },
            std::pair { "Low-pass response and modulation stress", &filterResponseAndStability },
            std::pair { "MIDI channel handling and voice stealing", &voiceStealingAndMidi },
            std::pair { "Pitch, extreme parameters, and sample rates", &pitchAndExtremes }
        };
        for (const auto& [name, test] : cases)
        {
            test();
            std::cout << "PASS " << name << '\n';
        }
    }
    catch (const std::exception& problem)
    {
        std::cerr << "FAIL " << problem.what() << '\n';
        return 1;
    }
}
