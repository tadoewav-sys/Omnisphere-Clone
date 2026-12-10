#pragma once

namespace nexus::dsp
{
struct LowPassCoefficients
{
    static LowPassCoefficients calculate(float cutoffHz, float resonance, double sampleRate) noexcept;
    float a1 = 0.0f;
    float a2 = 0.0f;
    float a3 = 0.0f;
};

class LowPass
{
public:
    void reset() noexcept;
    [[nodiscard]] float next(float input, const LowPassCoefficients&) noexcept;

private:
    float integrator1 = 0.0f;
    float integrator2 = 0.0f;
};
}
