#pragma once

#include "Core/VoiceEngine.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace nexus
{
enum class Parameter { waveform, transpose, fine, attack, decay, sustain, release, cutoff, resonance, output, count };

class Parameters
{
public:
    explicit Parameters(juce::AudioProcessor&);

    [[nodiscard]] static const char* id(Parameter) noexcept;
    [[nodiscard]] VoiceSettings read() const noexcept;
    [[nodiscard]] juce::RangedAudioParameter& get(Parameter) const;
    [[nodiscard]] juce::AudioProcessorValueTreeState& state() noexcept { return tree; }

    void save(juce::MemoryBlock&);
    void restore(const void* data, int size);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    static constexpr auto size = static_cast<std::size_t>(Parameter::count);
    juce::AudioProcessorValueTreeState tree;
    std::array<std::atomic<float>*, size> values {};
};
}
