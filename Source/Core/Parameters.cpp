#include "Core/Parameters.h"

#include <cmath>
#include <locale>
#include <sstream>

namespace nexus
{
namespace
{
constexpr std::array ids { "osc.waveform", "osc.transpose", "osc.fine",
                           "amp.attack", "amp.decay", "amp.sustain", "amp.release",
                           "filter.cutoff", "filter.resonance", "master.gain" };
constexpr auto stateType = "NexusEngineState";
constexpr auto schemaVersion = "1";

juce::AudioParameterFloatAttributes units(juce::String suffix, int digits, float scale = 1.0f)
{
    return juce::AudioParameterFloatAttributes {}
        .withStringFromValueFunction([=](float value, int length)
        {
            const auto text = juce::String(value * scale, digits) + suffix;
            return length > 0 && text.length() > length ? juce::String(value * scale, digits) : text;
        })
        .withValueFromStringFunction([=](const juce::String& text)
        {
            if (suffix == " ms" && text.trimEnd().endsWithIgnoreCase("s")
                && !text.trimEnd().endsWithIgnoreCase("ms"))
                return text.getFloatValue();
            if (suffix == " Hz" && text.trimEnd().endsWithIgnoreCase("kHz"))
                return text.getFloatValue() * 1000.0f;
            return text.getFloatValue() / scale;
        });
}

juce::NormalisableRange<float> range(float minimum, float maximum, float interval, float centre)
{
    juce::NormalisableRange<float> result { minimum, maximum, interval };
    result.setSkewForCentre(centre);
    return result;
}
}

const char* Parameters::id(Parameter parameter) noexcept
{
    return ids[static_cast<std::size_t>(parameter)];
}

Parameters::Parameters(juce::AudioProcessor& processor)
    : tree(processor, nullptr, stateType, makeLayout())
{
    static_assert(ids.size() == size);
    static_assert(std::atomic<float>::is_always_lock_free);

    for (std::size_t i = 0; i < values.size(); ++i)
        values[i] = tree.getRawParameterValue(ids[i]);
}

juce::AudioProcessorValueTreeState::ParameterLayout Parameters::makeLayout()
{
    using ParameterID = juce::ParameterID;
    using Float = juce::AudioParameterFloat;
    const VoiceSettings defaults;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterChoice>(
                   ParameterID { id(Parameter::waveform), 1 }, "Waveform",
                   juce::StringArray { "Sine", "Triangle", "Saw", "Square" }, static_cast<int>(defaults.waveform)),
               std::make_unique<juce::AudioParameterInt>(
                   ParameterID { id(Parameter::transpose), 1 }, "Transpose", -24, 24, 0,
                   juce::AudioParameterIntAttributes {}.withLabel("st")));

    auto add = [&](Parameter parameter, const char* name, juce::NormalisableRange<float> bounds,
                   float defaultValue, juce::AudioParameterFloatAttributes attributes)
    {
        layout.add(std::make_unique<Float>(ParameterID { id(parameter), 1 }, name, bounds, defaultValue, attributes));
    };

    add(Parameter::fine, "Fine tuning", { -100.0f, 100.0f, 1.0f }, defaults.fineCents, units(" ct", 0));
    add(Parameter::attack, "Attack", range(0.001f, 4.0f, 0.001f, 0.1f), defaults.amplitude.attack, units(" ms", 0, 1000.0f));
    add(Parameter::decay, "Decay", range(0.002f, 6.0f, 0.001f, 0.27f), defaults.amplitude.decay, units(" ms", 0, 1000.0f));
    add(Parameter::sustain, "Sustain", { 0.0f, 1.0f, 0.001f }, defaults.amplitude.sustain, units("%", 1, 100.0f));
    add(Parameter::release, "Release", range(0.005f, 8.0f, 0.001f, 0.45f), defaults.amplitude.release, units(" ms", 0, 1000.0f));
    add(Parameter::cutoff, "Cutoff", range(20.0f, 20000.0f, 1.0f, 1500.0f), defaults.cutoffHz, units(" Hz", 0));
    add(Parameter::resonance, "Resonance", { 0.0f, 1.0f, 0.001f }, defaults.resonance, units("%", 1, 100.0f));
    add(Parameter::output, "Master volume", { -60.0f, 6.0f, 0.1f }, defaults.masterDecibels, units(" dB", 1));
    return layout;
}

VoiceSettings Parameters::read() const noexcept
{
    const auto value = [this](Parameter parameter)
    {
        return values[static_cast<std::size_t>(parameter)]->load(std::memory_order_relaxed);
    };

    const auto shape = value(Parameter::waveform);
    const auto waveform = std::isfinite(shape) && shape >= 0.0f && shape < static_cast<float>(dsp::Waveform::count)
                              ? static_cast<dsp::Waveform>(static_cast<int>(shape))
                              : VoiceSettings {}.waveform;

    return {
        waveform,
        value(Parameter::transpose), value(Parameter::fine),
        { value(Parameter::attack), value(Parameter::decay), value(Parameter::sustain), value(Parameter::release) },
        value(Parameter::cutoff), value(Parameter::resonance), value(Parameter::output)
    };
}

juce::RangedAudioParameter& Parameters::get(Parameter parameter) const
{
    return *tree.getParameter(id(parameter));
}

void Parameters::save(juce::MemoryBlock& destination)
{
    auto copy = tree.copyState();
    copy.setProperty("schema", schemaVersion, nullptr);
    if (const auto xml = copy.createXml())
        juce::AudioProcessor::copyXmlToBinary(*xml, destination);
}

void Parameters::restore(const void* data, int bytes)
{
    const auto xml = juce::AudioProcessor::getXmlFromBinary(data, bytes);
    if (xml == nullptr || !xml->hasTagName(stateType) || xml->getStringAttribute("schema") != schemaVersion)
        return;

    auto incoming = juce::ValueTree::fromXml(*xml);
    std::array<bool, size> seen {};

    for (const auto& parameter : incoming)
    {
        if (!parameter.hasType("PARAM"))
            continue;

        const auto key = parameter.getProperty("id").toString();
        const auto match = std::find_if(ids.begin(), ids.end(), [&](const auto* candidate) { return key == candidate; });
        if (match == ids.end())
            continue;

        const auto index = static_cast<std::size_t>(match - ids.begin());
        std::istringstream input(parameter.getProperty("value").toString().toStdString());
        input.imbue(std::locale::classic());
        float value = 0.0f;
        input >> std::noskipws >> value;
        if (seen[index] || !input || !input.eof() || !std::isfinite(value))
            return;

        const auto& limits = get(static_cast<Parameter>(index)).getNormalisableRange();
        if (value < limits.start || value > limits.end)
            return;

        seen[index] = true;
    }

    if (std::all_of(seen.begin(), seen.end(), [](bool present) { return present; }))
        tree.replaceState(incoming);
}
}
