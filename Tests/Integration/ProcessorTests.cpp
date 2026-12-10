#include "PluginProcessor.h"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace
{
using nexus::Parameter;
using nexus::PluginProcessor;

void check(bool condition, std::string_view problem)
{
    if (!condition)
        throw std::runtime_error(std::string(problem));
}

void parameter(PluginProcessor& processor, Parameter id, float value)
{
    auto& control = processor.getParametersModel().get(id);
    control.setValueNotifyingHost(control.convertTo0to1(value));
}

void configure(PluginProcessor& processor, double rate, int blockSize)
{
    processor.setRateAndBufferSizeDetails(rate, blockSize);
    processor.prepareToPlay(rate, blockSize);
}

float render(PluginProcessor& processor, juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    processor.processBlock(audio, midi);
    check(midi.isEmpty(), "instrument produced MIDI output");

    float peak = 0.0f;
    for (int i = 0; i < audio.getNumSamples(); ++i)
    {
        const auto sample = audio.getSample(0, i);
        check(std::isfinite(sample) && std::abs(sample) < 1.0f, "non-finite or clipped audio");
        check(audio.getSample(1, i) == sample, "stereo outputs do not match");
        peak = std::max(peak, std::abs(sample));
    }
    return peak;
}

void midiTiming()
{
    PluginProcessor processor;
    check(processor.getTotalNumInputChannels() == 0 && processor.getTotalNumOutputChannels() == 2
           && processor.acceptsMidi() && !processor.producesMidi(), "invalid VST instrument bus configuration");
    auto mono = processor.getBusesLayout();
    mono.outputBuses.getReference(0) = juce::AudioChannelSet::mono();
    check(!processor.isBusesLayoutSupported(mono), "unsupported mono layout was accepted");

    configure(processor, 48000.0, 512);
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 163);
    const unsigned char systemExclusive[] { 0xf0, 1, 2, 3, 4, 0xf7 };
    midi.addEvent(juce::MidiMessage(systemExclusive, static_cast<int>(sizeof(systemExclusive))), 210);
    check(render(processor, audio, midi) > 0.005f, "MIDI note did not generate audio");

    for (int i = 0; i < 163; ++i)
        check(audio.getSample(0, i) == 0.0f, "note sounded before its MIDI sample offset");

    midi.addEvent(juce::MidiMessage::allSoundOff(1), 167);
    check(render(processor, audio, midi) > 0.005f, "note lost before all sound off");
    for (int i = 167; i < audio.getNumSamples(); ++i)
        check(audio.getSample(0, i) == 0.0f, "all sound off missed its MIDI sample offset");
}

void changingBlockAndSampleRates()
{
    PluginProcessor processor;
    processor.setNonRealtime(true);
    parameter(processor, Parameter::cutoff, 20000.0f);
    parameter(processor, Parameter::resonance, 1.0f);
    parameter(processor, Parameter::output, 6.0f);
    parameter(processor, Parameter::release, 0.005f);

    for (const auto rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        configure(processor, rate, 64);
        auto accumulatedPeak = 0.0f;
        for (const auto size : { 0, 1, 17, 64, 511, 1024, 2048 })
        {
            juce::AudioBuffer<float> audio(2, size);
            juce::MidiBuffer midi;
            if (size == 1)
                for (int i = 0; i < 36; ++i)
                    midi.addEvent(juce::MidiMessage::noteOn(1, 36 + i, 1.0f), 0);

            accumulatedPeak = std::max(accumulatedPeak, render(processor, audio, midi));
        }
        check(accumulatedPeak > 0.005f, "offline processing at this sample rate was silent");

        juce::AudioBuffer<float> release(2, 2048);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::allNotesOff(1), 0);
        (void) render(processor, release, midi);
        check(render(processor, release, midi) == 0.0f, "reconfiguration left a stuck voice");
        processor.releaseResources();
    }
}

void stateAndInstances()
{
    PluginProcessor source;
    constexpr auto parameterCount = static_cast<std::size_t>(Parameter::count);
    constexpr std::array<float, parameterCount> targets { 3, 24, -100, 4, 6, 0, 8, 20000, 1, 6 };
    for (std::size_t i = 0; i < targets.size(); ++i)
        parameter(source, static_cast<Parameter>(i), targets[i]);

    juce::MemoryBlock state;
    source.getStateInformation(state);
    check(state.getSize() > 0, "state was empty");

    PluginProcessor restored;
    restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    for (std::size_t i = 0; i < targets.size(); ++i)
    {
        const auto& value = restored.getParametersModel().get(static_cast<Parameter>(i));
        check(std::abs(value.convertFrom0to1(value.getValue()) - targets[i]) < 0.0001f,
              "parameter did not survive state round trip");
    }

    auto malformed = juce::AudioProcessor::getXmlFromBinary(state.getData(), static_cast<int>(state.getSize()));
    check(malformed != nullptr && malformed->getFirstChildElement() != nullptr, "no serialized XML parameters");
    malformed->getFirstChildElement()->setAttribute("value", "3.14xyz");
    juce::MemoryBlock invalid;
    juce::AudioProcessor::copyXmlToBinary(*malformed, invalid);
    parameter(restored, Parameter::waveform, 1.0f);
    restored.setStateInformation(invalid.getData(), static_cast<int>(invalid.getSize()));
    check(restored.getParametersModel().read().waveform == nexus::dsp::Waveform::triangle,
          "malformed state overwrote live parameters");

    malformed->setAttribute("schema", "999");
    juce::AudioProcessor::copyXmlToBinary(*malformed, invalid);
    restored.setStateInformation(invalid.getData(), static_cast<int>(invalid.getSize()));
    restored.setStateInformation(nullptr, 0);
    check(restored.getParametersModel().read().waveform == nexus::dsp::Waveform::triangle,
          "incompatible state overwrote live parameters");

    configure(source, 48000.0, 256);
    configure(restored, 44100.0, 256);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> sourceAudio(2, 256);
    juce::AudioBuffer<float> restoredAudio(2, 256);
    midi.addEvent(juce::MidiMessage::noteOn(1, 65, 1.0f), 0);
    (void) render(source, sourceAudio, midi);
    check(render(restored, restoredAudio, midi) == 0.0f, "voice state leaked across instances");
    check(source.getParametersModel().read().waveform == nexus::dsp::Waveform::square,
          "parameter state leaked across instances");
}

void previewNotesAndTelemetry()
{
    PluginProcessor processor;
    parameter(processor, Parameter::release, 0.005f);
    configure(processor, 48000.0, 1024);
    juce::AudioBuffer<float> audio(2, 1024);
    juce::MidiBuffer midi;
    processor.previewNote(69, true);
    const auto peak = render(processor, audio, midi);
    check(peak > 0.005f && processor.getTelemetry().readVoiceCount() == 1
           && processor.getTelemetry().readPeak() == peak, "preview or peak telemetry failed");

    bool scopeHasSignal = false;
    for (const auto sample : processor.getTelemetry().readScope())
        scopeHasSignal = scopeHasSignal || std::abs(sample) > 0.005f;
    check(scopeHasSignal, "scope was silent for an active note");

    processor.previewNote(69, false);
    (void) render(processor, audio, midi);
    check(render(processor, audio, midi) == 0.0f, "preview note release failed");

    for (int i = 0; i < 320; ++i)
        processor.previewNote(69, i % 2 == 0);
    check(render(processor, audio, midi) == 0.0f, "preview queue overflow left a stuck note");
}
}

int main()
{
    const juce::ScopedJuceInitialiser_GUI juce;
    try
    {
        const std::array cases {
            std::pair { "Stereo VST instrument layout and sample-accurate MIDI", &midiTiming },
            std::pair { "Offline processing, variable blocks, and sample rates", &changingBlockAndSampleRates },
            std::pair { "Versioned state round trip and instance isolation", &stateAndInstances },
            std::pair { "On-screen note routing and lock-free telemetry", &previewNotesAndTelemetry }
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
