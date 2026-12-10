#include "PluginEditor.h"
#include "Product.h"

namespace nexus
{
namespace
{
constexpr int margin = 20;
constexpr int gap = 12;
constexpr int inset = 15;
constexpr int titleHeight = 22;

juce::Rectangle<int> panelTitle(juce::Rectangle<int> card)
{
    return card.reduced(inset, inset).removeFromTop(titleHeight);
}

juce::Rectangle<int> panelBody(juce::Rectangle<int> card)
{
    auto body = card.reduced(inset, inset);
    body.removeFromTop(titleHeight + 6);
    return body;
}

void layoutKnobs(juce::Rectangle<int> area, std::initializer_list<ui::Knob*> knobs)
{
    auto remaining = static_cast<int>(knobs.size());
    for (auto* knob : knobs)
    {
        const auto cell = area.removeFromLeft(area.getWidth() / remaining--);
        knob->setBounds(cell.reduced(2, 0));
    }
}
}

PluginEditor::PluginEditor(PluginProcessor& owner)
    : AudioProcessorEditor(owner), processor(owner),
      waveform(owner.getParametersModel()),
      transpose(owner.getParametersModel(), Parameter::transpose, "Transpose"),
      fine(owner.getParametersModel(), Parameter::fine, "Fine"),
      attack(owner.getParametersModel(), Parameter::attack, "Attack"),
      decay(owner.getParametersModel(), Parameter::decay, "Decay"),
      sustain(owner.getParametersModel(), Parameter::sustain, "Sustain"),
      release(owner.getParametersModel(), Parameter::release, "Release"),
      cutoff(owner.getParametersModel(), Parameter::cutoff, "Cutoff"),
      resonance(owner.getParametersModel(), Parameter::resonance, "Resonance"),
      master(owner.getParametersModel(), Parameter::output, "Volume"),
      keyboard([&owner](int note, bool isDown) { owner.previewNote(note, isDown); }),
      tooltips(this, 650)
{
    setLookAndFeel(&theme);
    setOpaque(true);
    for (auto* child : std::initializer_list<juce::Component*> {
             &waveform, &transpose, &fine, &attack, &decay, &sustain, &release,
             &cutoff, &resonance, &master, &scope, &envelope, &meter, &keyboard })
        addAndMakeVisible(child);

    setResizable(true, true);
    setResizeLimits(740, 585, 1560, 1040);
    setSize(1000, 660);
    timerCallback();
    startTimerHz(30);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void PluginEditor::resized()
{
    auto area = getLocalBounds().reduced(margin);
    header = area.removeFromTop(53);
    area.removeFromTop(gap);
    keysPanel = area.removeFromBottom(juce::jlimit(92, 138, getHeight() / 6));
    area.removeFromBottom(gap);
    sourcePanel = area.removeFromTop(juce::roundToInt(static_cast<float>(area.getHeight()) * 0.48f));
    area.removeFromTop(gap);

    ampPanel = area.removeFromLeft(juce::roundToInt(static_cast<float>(area.getWidth() - 2 * gap) * 0.48f));
    area.removeFromLeft(gap);
    filterPanel = area.removeFromLeft(juce::roundToInt(static_cast<float>(area.getWidth() - gap) * 0.53f));
    area.removeFromLeft(gap);
    masterPanel = area;

    auto sourceBody = sourcePanel.reduced(inset, inset);
    auto oscillatorControls = sourceBody.removeFromLeft(juce::roundToInt(static_cast<float>(sourceBody.getWidth()) * 0.39f));
    sourceBody.removeFromLeft(18);
    scope.setBounds(sourceBody);
    oscillatorControls.removeFromTop(titleHeight + 4);
    waveform.setBounds(oscillatorControls.removeFromTop(29));
    oscillatorControls.removeFromTop(4);
    layoutKnobs(oscillatorControls, { &transpose, &fine });

    auto amp = panelBody(ampPanel);
    envelope.setBounds(amp.removeFromTop(juce::jlimit(22, 70, amp.getHeight() - 105)));
    layoutKnobs(amp, { &attack, &decay, &sustain, &release });

    layoutKnobs(panelBody(filterPanel), { &cutoff, &resonance });
    auto masterBody = panelBody(masterPanel);
    const auto meterWidth = juce::jlimit(68, 88, masterBody.getWidth() / 2);
    meter.setBounds(masterBody.removeFromRight(meterWidth).reduced(5, 3));
    master.setBounds(masterBody);

    keyboard.setBounds(panelBody(keysPanel).expanded(0, 3).translated(0, 3));
}

void PluginEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff192534), bounds.getTopLeft(),
                                           ui::background, bounds.getBottomRight(), false));
    g.fillAll();

    auto brand = header;
    const auto logo = brand.removeFromLeft(48).withSizeKeepingCentre(42, 42).toFloat();
    g.setColour(ui::accentDeep.withAlpha(0.16f));
    g.fillRoundedRectangle(logo, 9.0f);
    g.setColour(ui::accent.withAlpha(0.32f));
    g.drawRoundedRectangle(logo, 9.0f, 1.0f);

    const auto art = logo.reduced(9.0f);
    juce::Path mark;
    mark.startNewSubPath(art.getX(), art.getBottom());
    mark.lineTo(art.getX(), art.getY());
    mark.lineTo(art.getRight(), art.getBottom());
    mark.lineTo(art.getRight(), art.getY());
    g.setGradientFill(juce::ColourGradient(ui::accentDeep, logo.getBottomLeft(), ui::accent, logo.getTopRight(), false));
    g.strokePath(mark, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    brand.removeFromLeft(13);
    g.setColour(ui::text);
    g.setFont(ui::font(28.0f, true));
    g.drawText(product::name, brand.removeFromTop(33), juce::Justification::centredLeft);
    ui::drawCaption(g, "VIRTUAL ANALOG SYNTHESIZER", brand);

    auto status = header.withTrimmedTop(12).withTrimmedBottom(12).removeFromRight(125);
    g.setColour(ui::recessed);
    g.fillRoundedRectangle(status.toFloat(), 7.0f);
    g.setColour(ui::border);
    g.drawRoundedRectangle(status.toFloat().reduced(0.5f), 7.0f, 1.0f);
    auto indicator = status.reduced(9, 0).removeFromLeft(10).withSizeKeepingCentre(6, 6);
    g.setColour(activeVoices > 0 ? ui::accent : ui::muted);
    g.fillEllipse(indicator.toFloat());
    ui::drawCaption(g, juce::String(activeVoices) + " / " + juce::String(VoiceEngine::maxVoices) + " VOICES",
                    status.withTrimmedLeft(23));

    for (const auto card : { sourcePanel, ampPanel, filterPanel, masterPanel, keysPanel })
        ui::paintPanel(g, card);

    const auto title = [&g](const char* name, juce::Rectangle<int> card)
    {
        g.setColour(ui::text);
        g.setFont(ui::font(17.0f, true));
        g.drawText(name, panelTitle(card), juce::Justification::centredLeft);
    };
    title("Oscillator", sourcePanel);
    title("Amplitude", ampPanel);
    title("Low-pass filter", filterPanel);
    title("Master output", masterPanel);
    title("Keyboard", keysPanel);
    ui::drawCaption(g, "C3 to C6", panelTitle(keysPanel), juce::Justification::centredRight);
}

void PluginEditor::timerCallback()
{
    const auto settings = processor.getParametersModel().read();
    const auto& telemetry = processor.getTelemetry();
    scope.update(settings.waveform, telemetry);
    envelope.update(settings.amplitude);
    meter.update(telemetry.readPeak());
    const auto count = telemetry.readVoiceCount();
    if (count != activeVoices)
    {
        activeVoices = count;
        repaint(header);
    }
}
}
