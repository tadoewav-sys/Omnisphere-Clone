#include "DSP/Oscillator.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nexus::dsp
{
namespace
{
double wrap(double phase) noexcept
{
    return phase - std::floor(phase);
}

// Local polynomial correction spanning one sample on each side of a step.
double polyBlep(double phase, double step) noexcept
{
    if (phase < step)
    {
        const auto distance = 1.0 - phase / step;
        return -distance * distance;
    }

    if (phase > 1.0 - step)
    {
        const auto distance = 1.0 + (phase - 1.0) / step;
        return distance * distance;
    }

    return 0.0;
}

// Integral of the BLEP correction, used where the triangle changes slope.
double polyBlamp(double phase, double step) noexcept
{
    const auto distance = std::max(0.0, 1.0 - std::min(phase, 1.0 - phase) / step);
    return step * distance * distance * distance / 3.0;
}
}

float Oscillator::next(Waveform shape, double frequency, double sampleRate) noexcept
{
    const auto step = std::clamp(frequency / sampleRate, 1.0e-9, 0.45);
    const auto current = phase;
    phase = wrap(current + step);

    switch (shape)
    {
        case Waveform::sine:
            return static_cast<float>(std::sin(current * 2.0 * std::numbers::pi));
        case Waveform::triangle:
        {
            const auto corner = wrap(current + 0.5);
            const auto triangle = 1.0 - 4.0 * std::abs(current - 0.5);
            return static_cast<float>(triangle + 4.0 * (polyBlamp(current, step) - polyBlamp(corner, step)));
        }
        case Waveform::saw:
            return static_cast<float>(2.0 * current - 1.0 - polyBlep(current, step));
        case Waveform::square:
            return static_cast<float>((current < 0.5 ? 1.0 : -1.0)
                                      + polyBlep(current, step) - polyBlep(wrap(current + 0.5), step));
        case Waveform::count:
            break;
    }

    return 0.0f;
}
}
