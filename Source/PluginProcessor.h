#pragma once

#include "Core/AudioTelemetry.h"
#include "Core/Parameters.h"
#include "Core/VoiceEngine.h"

namespace nexus
{
class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();

    [[nodiscard]] const juce::String getName() const override;
    [[nodiscard]] bool acceptsMidi() const override { return true; }
    [[nodiscard]] bool producesMidi() const override { return false; }
    [[nodiscard]] bool isMidiEffect() const override { return false; }
    [[nodiscard]] double getTailLengthSeconds() const override { return 8.003; }

    void prepareToPlay(double sampleRate, int maximumBlockSize) override;
    void releaseResources() override;
    void reset() override;
    [[nodiscard]] bool isBusesLayoutSupported(const BusesLayout&) const override;
    using AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    [[nodiscard]] bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Init"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // Called by the editor on the message thread. A separate channel isolates preview keys.
    void previewNote(int note, bool down) noexcept;
    [[nodiscard]] Parameters& getParametersModel() noexcept { return parameters; }
    [[nodiscard]] const AudioTelemetry& getTelemetry() const noexcept { return telemetry; }

private:
    void processMidi(const juce::MidiMessageMetadata&) noexcept;
    void applyPreviewEvents() noexcept;

    Parameters parameters;
    VoiceEngine synth;
    AudioTelemetry telemetry;

    struct PreviewEvent { int note = 0; bool down = false; };
    static constexpr int queueCapacity = 128;
    juce::AbstractFifo previewQueue { queueCapacity };
    std::array<PreviewEvent, queueCapacity> previewEvents {};
    std::atomic<int> previewOverflow { 0 };
};
}
