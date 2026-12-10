#include "DSP/LowPass.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nexus::dsp
{
LowPassCoefficients LowPassCoefficients::calculate(float cutoffHz, float resonance, double sampleRate) noexcept
{
    // Topology-preserving transform of a two-integrator state-variable filter.
    // Limit the prewarp below Nyquist and bound Q for stable fast modulation.
    const auto cutoff = std::clamp(static_cast<double>(cutoffHz), 5.0, sampleRate * 0.45);
    const auto g = static_cast<float>(std::tan(std::numbers::pi * cutoff / sampleRate));
    const auto q = 0.70710678f + 5.29289322f * std::clamp(resonance, 0.0f, 1.0f);
    const auto a1 = 1.0f / (1.0f + g * (g + 1.0f / q));
    const auto a2 = g * a1;
    return { a1, a2, g * a2 };
}

void LowPass::reset() noexcept
{
    integrator1 = 0.0f;
    integrator2 = 0.0f;
}

float LowPass::next(float input, const LowPassCoefficients& coefficients) noexcept
{
    const auto difference = input - integrator2;
    const auto band = coefficients.a1 * integrator1 + coefficients.a2 * difference;
    const auto low = integrator2 + coefficients.a2 * integrator1 + coefficients.a3 * difference;

    integrator1 = 2.0f * band - integrator1;
    integrator2 = 2.0f * low - integrator2;

    if (!std::isfinite(low) || !std::isfinite(integrator1) || !std::isfinite(integrator2))
    {
        reset();
        return 0.0f;
    }

    return low;
}
}
