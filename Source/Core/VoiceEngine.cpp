#include "Core/VoiceEngine.h"

#include <algorithm>
#include <cmath>

namespace nexus
{
namespace
{
float dbToGain(float decibels) noexcept
{
    return std::pow(10.0f, decibels / 20.0f);
}

bool validChannel(int channel) noexcept
{
    return channel >= 0 && channel <= VoiceEngine::previewChannel;
}

float bounded(float value, float lower, float upper, float fallback) noexcept
{
    return std::isfinite(value) ? std::clamp(value, lower, upper) : fallback;
}

float protectHeadroom(float sample) noexcept
{
    constexpr float knee = 0.8f;
    const auto magnitude = std::abs(sample);

    if (magnitude <= knee)
        return sample;

    const auto excess = magnitude - knee;
    return std::copysign(knee + (1.0f - knee) * excess / (excess + (1.0f - knee)), sample);
}
}

void VoiceEngine::Ramp::reset(float value) noexcept
{
    current = target = value;
    remaining = 0;
}

void VoiceEngine::Ramp::setTarget(float value, int samples) noexcept
{
    if (target == value)
        return;

    target = value;
    remaining = samples;
    increment = (target - current) / static_cast<float>(samples);
}

float VoiceEngine::Ramp::next() noexcept
{
    if (remaining > 0)
    {
        current += increment;
        if (--remaining == 0)
            current = target;
    }

    return current;
}

void VoiceEngine::prepare(double newSampleRate, const VoiceSettings& initial) noexcept
{
    sampleRate = std::isfinite(newSampleRate) ? std::clamp(newSampleRate, 1000.0, 768000.0) : 48000.0;
    smoothingSamples = static_cast<int>(std::lround(sampleRate * 0.012));
    stealSamples = static_cast<int>(std::lround(sampleRate * 0.003));
    setSettings(initial);
    reset();
}

void VoiceEngine::reset() noexcept
{
    voices = {};
    channels = {};
    stolenHeldNotes = {};
    age = 0;
    tuning.reset(settings.transpose + settings.fineCents * 0.01f);
    cutoff.reset(settings.cutoffHz);
    resonance.reset(settings.resonance);
    gain.reset(dbToGain(settings.masterDecibels));
    appliedCutoff = settings.cutoffHz;
    appliedResonance = settings.resonance;
    coefficients = dsp::LowPassCoefficients::calculate(appliedCutoff, appliedResonance, sampleRate);
}

void VoiceEngine::setSettings(const VoiceSettings& next) noexcept
{
    settings.waveform = next.waveform >= dsp::Waveform::sine && next.waveform < dsp::Waveform::count
                            ? next.waveform : dsp::Waveform::sine;
    settings.transpose = bounded(next.transpose, -24.0f, 24.0f, 0.0f);
    settings.fineCents = bounded(next.fineCents, -100.0f, 100.0f, 0.0f);
    settings.cutoffHz = bounded(next.cutoffHz, 20.0f, 20000.0f, 3200.0f);
    settings.resonance = bounded(next.resonance, 0.0f, 1.0f, 0.18f);
    settings.masterDecibels = bounded(next.masterDecibels, -60.0f, 6.0f, -9.0f);
    settings.amplitude = {
        bounded(next.amplitude.attack, 0.001f, 4.0f, 0.009f),
        bounded(next.amplitude.decay, 0.002f, 6.0f, 0.28f),
        bounded(next.amplitude.sustain, 0.0f, 1.0f, 0.66f),
        bounded(next.amplitude.release, 0.005f, 8.0f, 0.36f)
    };

    tuning.setTarget(settings.transpose + settings.fineCents * 0.01f, smoothingSamples);
    cutoff.setTarget(settings.cutoffHz, smoothingSamples);
    resonance.setTarget(settings.resonance, smoothingSamples);
    if (settings.masterDecibels != lastGainDb)
    {
        gain.setTarget(dbToGain(settings.masterDecibels), smoothingSamples);
        lastGainDb = settings.masterDecibels;
    }
}

VoiceEngine::Voice& VoiceEngine::chooseVoice() noexcept
{
    Voice* oldest = &voices.front();
    Voice* quietestRelease = nullptr;

    for (auto& voice : voices)
    {
        if (!voice.envelope.active())
            return voice;

        if (voice.age < oldest->age)
            oldest = &voice;

        if (voice.envelope.releasing()
            && (quietestRelease == nullptr || voice.envelope.level() < quietestRelease->envelope.level()
                || (voice.envelope.level() == quietestRelease->envelope.level() && voice.age < quietestRelease->age)))
            quietestRelease = &voice;
    }

    return quietestRelease != nullptr ? *quietestRelease : *oldest;
}

void VoiceEngine::noteOn(int channel, int note, float velocity) noexcept
{
    if (!validChannel(channel) || note < 0 || note > 127 || !std::isfinite(velocity))
        return;

    if (velocity <= 0.0f)
    {
        noteOff(channel, note);
        return;
    }

    auto& voice = chooseVoice();
    if (voice.held)
    {
        // The oldest held occurrence of this note was stolen. Consume its eventual
        // note-off before releasing a newer occurrence of the same MIDI note.
        auto& count = stolenHeldNotes[static_cast<std::size_t>(voice.channel)][static_cast<std::size_t>(voice.note)];
        if (count < std::numeric_limits<std::uint16_t>::max())
            ++count;
    }

    voice.stealTail = voice.last;
    voice.tailRemaining = stealSamples;
    voice.oscillator.reset();
    voice.envelope.reset();
    voice.filter.reset();
    voice.channel = channel;
    voice.note = note;
    voice.held = true;
    voice.age = ++age;
    voice.frequency = 440.0 * std::exp2((note - 69) / 12.0);
    voice.velocityGain = std::sqrt(std::min(velocity, 1.0f));
    voice.envelope.noteOn(settings.amplitude, sampleRate);
}

void VoiceEngine::noteOff(int channel, int note) noexcept
{
    if (!validChannel(channel) || note < 0 || note > 127)
        return;

    auto& stolen = stolenHeldNotes[static_cast<std::size_t>(channel)][static_cast<std::size_t>(note)];
    if (stolen > 0)
    {
        --stolen;
        return;
    }

    Voice* oldestMatch = nullptr;
    for (auto& voice : voices)
        if (voice.held && voice.channel == channel && voice.note == note
            && (oldestMatch == nullptr || voice.age < oldestMatch->age))
            oldestMatch = &voice;

    if (oldestMatch == nullptr)
        return;

    oldestMatch->held = false;
    if (!channels[static_cast<std::size_t>(channel)].sustain)
        oldestMatch->envelope.noteOff(settings.amplitude, sampleRate);
}

void VoiceEngine::setPitchBend(int channel, int value) noexcept
{
    if (!validChannel(channel))
        return;

    value = std::clamp(value, 0, 16383) - 8192;
    const auto divisor = value < 0 ? 8192.0f : 8191.0f;
    channels[static_cast<std::size_t>(channel)].bend.setTarget(2.0f * static_cast<float>(value) / divisor,
                                                              smoothingSamples);
}

void VoiceEngine::releaseSustained(int channel) noexcept
{
    for (auto& voice : voices)
        if (voice.channel == channel && !voice.held)
            voice.envelope.noteOff(settings.amplitude, sampleRate);
}

void VoiceEngine::controlChange(int channel, int controller, int value) noexcept
{
    if (!validChannel(channel))
        return;

    auto& source = channels[static_cast<std::size_t>(channel)];
    switch (controller)
    {
        case 64:
            source.sustain = value >= 64;
            if (!source.sustain)
                releaseSustained(channel);
            break;

        case 120:
            stolenHeldNotes[static_cast<std::size_t>(channel)] = {};
            for (auto& voice : voices)
                if (voice.channel == channel)
                    voice = {};
            break;

        case 121:
            source.sustain = false;
            setPitchBend(channel, 8192);
            releaseSustained(channel);
            break;

        case 123:
            stolenHeldNotes[static_cast<std::size_t>(channel)] = {};
            for (auto& voice : voices)
                if (voice.channel == channel && voice.held)
                {
                    voice.held = false;
                    if (!source.sustain)
                        voice.envelope.noteOff(settings.amplitude, sampleRate);
                }
            break;

        default:
            break;
    }
}

float VoiceEngine::nextSample() noexcept
{
    const auto masterGain = gain.next();
    const auto currentTuning = tuning.next();
    const auto cutoffHz = cutoff.next();
    const auto emphasis = resonance.next();

    if (cutoffHz != appliedCutoff || emphasis != appliedResonance)
    {
        coefficients = dsp::LowPassCoefficients::calculate(cutoffHz, emphasis, sampleRate);
        appliedCutoff = cutoffHz;
        appliedResonance = emphasis;
    }

    for (auto& channel : channels)
        if (channel.bend.remaining > 0)
            channel.pitchRatio = std::exp2(channel.bend.next() / 12.0);

    if (currentTuning != appliedTuning)
    {
        tuningRatio = std::exp2(currentTuning / 12.0);
        appliedTuning = currentTuning;
    }

    float mix = 0.0f;
    for (auto& voice : voices)
    {
        float sample = 0.0f;
        if (voice.envelope.active())
        {
            const auto bend = channels[static_cast<std::size_t>(voice.channel)].pitchRatio;
            const auto signal = voice.oscillator.next(settings.waveform, voice.frequency * tuningRatio * bend, sampleRate);
            sample = voice.filter.next(signal, coefficients)
                     * voice.envelope.next(settings.amplitude, sampleRate) * voice.velocityGain;
        }

        // Fade the outgoing contribution from its final sample as the new voice attacks.
        if (voice.tailRemaining > 0)
            sample += voice.stealTail * (static_cast<float>(voice.tailRemaining--) / static_cast<float>(stealSamples));

        voice.last = sample;
        mix += sample;
    }

    return protectHeadroom(mix * (0.16f * masterGain));
}

int VoiceEngine::activeVoiceCount() const noexcept
{
    return static_cast<int>(std::count_if(voices.begin(), voices.end(), [](const Voice& voice)
    {
        return voice.envelope.active();
    }));
}
}
