#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Product.h"

#include <cmath>

namespace nexus
{
PluginProcessor::PluginProcessor()
    : AudioProcessor(BusesProperties().withOutput("Stereo output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this)
{
}

const juce::String PluginProcessor::getName() const
{
    return product::name;
}

void PluginProcessor::prepareToPlay(double sampleRate, int)
{
    synth.prepare(sampleRate, parameters.read());
    telemetry.reset();
}

void PluginProcessor::releaseResources()
{
    reset();
}

void PluginProcessor::reset()
{
    synth.reset();
    telemetry.reset();
}

bool PluginProcessor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    return layout.inputBuses.isEmpty() && layout.outputBuses.size() == 1
           && layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PluginProcessor::previewNote(int note, bool down) noexcept
{
    const auto write = previewQueue.write(1);
    if (write.blockSize1 == 1)
        previewEvents[static_cast<std::size_t>(write.startIndex1)] = { note, down };
    else
        previewOverflow.store(1, std::memory_order_release);
}

void PluginProcessor::applyPreviewEvents() noexcept
{
    const auto read = previewQueue.read(queueCapacity);
    if (previewOverflow.exchange(0, std::memory_order_acq_rel) != 0)
    {
        synth.controlChange(VoiceEngine::previewChannel, 123, 0);
        return;
    }

    read.forEach([this](int index)
    {
        const auto [note, down] = previewEvents[static_cast<std::size_t>(index)];
        if (down)
            synth.noteOn(VoiceEngine::previewChannel, note, 0.8f);
        else
            synth.noteOff(VoiceEngine::previewChannel, note);
    });
}

void PluginProcessor::processMidi(const juce::MidiMessageMetadata& event) noexcept
{
    // Read short messages in place, avoiding a MidiMessage allocation for SysEx.
    if (event.numBytes != 3 || event.data[1] >= 128 || event.data[2] >= 128)
        return;

    const auto command = event.data[0] & 0xf0;
    const auto channel = event.data[0] & 0x0f;
    const auto first = event.data[1];
    const auto second = event.data[2];

    switch (command)
    {
        case 0x80: synth.noteOff(channel, first); break;
        case 0x90: synth.noteOn(channel, first, static_cast<float>(second) / 127.0f); break;
        case 0xb0: synth.controlChange(channel, first, second); break;
        case 0xe0: synth.setPitchBend(channel, first | (second << 7)); break;
        default: break;
    }
}

void PluginProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    const juce::ScopedNoDenormals noDenormals;
    synth.setSettings(parameters.read());
    applyPreviewEvents();

    auto* const* channels = audio.getArrayOfWritePointers();
    const auto sampleCount = audio.getNumSamples();
    int cursor = 0;
    float peak = 0.0f;

    const auto renderTo = [&](int end)
    {
        for (; cursor < end; ++cursor)
        {
            const auto sample = synth.nextSample();
            for (int channel = 0; channel < audio.getNumChannels(); ++channel)
                channels[channel][cursor] = sample;

            peak = std::max(peak, std::abs(sample));
            telemetry.push(sample);
        }
    };

    for (const auto event : midi)
    {
        renderTo(std::clamp(event.samplePosition, cursor, sampleCount));
        processMidi(event);
    }

    renderTo(sampleCount);
    if (sampleCount > 0)
        telemetry.publish(peak, synth.activeVoiceCount());

    midi.clear();
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor(*this);
}

void PluginProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    parameters.save(destination);
}

void PluginProcessor::setStateInformation(const void* data, int size)
{
    parameters.restore(data, size);
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new nexus::PluginProcessor();
}
