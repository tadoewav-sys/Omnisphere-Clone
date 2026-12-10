#include "UI/Keyboard.h"

namespace nexus::ui
{
namespace
{
constexpr int firstNote = 48;
constexpr int lastNote = 84;
constexpr int whiteCount = 22;
constexpr std::array whiteOffsets { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
constexpr bool isBlack(int note) noexcept
{
    const auto pitch = note % 12;
    return pitch == 1 || pitch == 3 || pitch == 6 || pitch == 8 || pitch == 10;
}
}

Keyboard::Keyboard(std::function<void(int, bool)> noteEvent) : callback(std::move(noteEvent))
{
    setTitle("MIDI preview keyboard, C3 to C6");
    setRepaintsOnMouseActivity(true);
}

Keyboard::~Keyboard()
{
    play(-1);
}

juce::Rectangle<float> Keyboard::keyBounds(int note) const noexcept
{
    const auto area = getLocalBounds().toFloat();
    const auto index = note - firstNote;
    const auto whiteIndex = index / 12 * 7 + whiteOffsets[static_cast<std::size_t>(index % 12)];
    const auto whiteWidth = area.getWidth() / static_cast<float>(whiteCount);
    const auto x = static_cast<float>(whiteIndex) * whiteWidth;
    if (isBlack(note))
        return { x + whiteWidth * 0.70f, 0.0f, whiteWidth * 0.60f, area.getHeight() * 0.61f };

    return { x, 0.0f, whiteWidth, area.getHeight() };
}

void Keyboard::paint(juce::Graphics& g)
{
    const auto drawKey = [this, &g](int note, bool black)
    {
        const auto key = keyBounds(note).reduced(black ? 0.45f : 0.65f, 0.25f);
        const auto hover = isMouseOver() && findNote(getMouseXYRelative().toFloat()) == note;
        const auto top = black ? juce::Colour(0xff263241) : juce::Colour(0xffe6eff8);
        const auto bottom = black ? juce::Colour(0xff0e141e) : juce::Colour(0xffb6c8dc);
        auto tone = note == heldNote ? accent : top;
        if (hover)
            tone = tone.interpolatedWith(accent, 0.34f);

        g.setGradientFill(juce::ColourGradient(tone, key.getTopLeft(), bottom, key.getBottomLeft(), false));
        g.fillRoundedRectangle(key, 3.0f);

        if (note % 12 == 0 && key.getHeight() >= 26.0f)
        {
            g.setFont(font(10.0f, true));
            g.setColour(juce::Colour(0xff364b61));
            g.drawText("C" + juce::String(note / 12 - 1), key.toNearestInt().removeFromBottom(15),
                       juce::Justification::centred);
        }
    };

    for (int note = firstNote; note <= lastNote; ++note)
        if (!isBlack(note))
            drawKey(note, false);

    for (int note = firstNote; note <= lastNote; ++note)
        if (isBlack(note))
            drawKey(note, true);
}

int Keyboard::findNote(juce::Point<float> point) const noexcept
{
    for (int note = firstNote; note <= lastNote; ++note)
        if (isBlack(note) && keyBounds(note).contains(point))
            return note;

    for (int note = firstNote; note <= lastNote; ++note)
        if (!isBlack(note) && keyBounds(note).contains(point))
            return note;

    return -1;
}

void Keyboard::mouseDown(const juce::MouseEvent& event)
{
    if (event.mods.isLeftButtonDown())
        play(findNote(event.position));
}

void Keyboard::mouseDrag(const juce::MouseEvent& event)
{
    if (event.mods.isLeftButtonDown())
        play(findNote(event.position));
}

void Keyboard::mouseUp(const juce::MouseEvent&)
{
    play(-1);
}

void Keyboard::visibilityChanged()
{
    if (!isShowing())
        play(-1);
}

void Keyboard::play(int note)
{
    if (note == heldNote)
        return;

    if (heldNote >= 0)
        callback(heldNote, false);

    heldNote = note;
    if (heldNote >= 0)
        callback(heldNote, true);

    repaint();
}
}
