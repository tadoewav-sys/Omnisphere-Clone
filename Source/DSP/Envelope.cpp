#include "DSP/Envelope.h"

#include <algorithm>
#include <cmath>

namespace nexus::dsp
{
void Envelope::reset() noexcept
{
    stage = Stage::idle;
    current = 0.0;
    value = 0.0f;
    remaining = 0;
}

void Envelope::begin(Stage nextStage, float nextTarget, float seconds, double sampleRate) noexcept
{
    stage = nextStage;
    target = nextTarget;
    remaining = std::max(1, static_cast<int>(std::lround(seconds * sampleRate)));
    increment = (target - current) / remaining;
}

void Envelope::noteOn(const Adsr& settings, double sampleRate) noexcept
{
    begin(Stage::attack, 1.0f, settings.attack, sampleRate);
}

void Envelope::noteOff(const Adsr& settings, double sampleRate) noexcept
{
    if (active() && !releasing())
        begin(Stage::release, 0.0f, settings.release, sampleRate);
}

float Envelope::next(const Adsr& settings, double sampleRate) noexcept
{
    if (stage == Stage::idle)
        return 0.0f;

    if (stage == Stage::sustain)
    {
        // Follow automation with a short ramp to avoid sustain-level steps.
        current += (settings.sustain - current) * std::min(1.0, 1.0 / (0.008 * sampleRate));
        value = static_cast<float>(current);
        return value;
    }

    current += increment;
    if (--remaining == 0)
    {
        current = target;
        switch (stage)
        {
            case Stage::attack:  begin(Stage::decay, settings.sustain, settings.decay, sampleRate); break;
            case Stage::decay:   stage = Stage::sustain; break;
            case Stage::release: stage = Stage::idle; break;
            case Stage::idle:
            case Stage::sustain: break;
        }
    }

    value = static_cast<float>(current);
    return value;
}
}
