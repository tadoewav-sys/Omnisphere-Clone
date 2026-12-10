#pragma once

namespace nexus::dsp
{
enum class Waveform { sine, triangle, saw, square, count };

class Oscillator
{
public:
    void reset() noexcept { phase = 0.0; }
    [[nodiscard]] float next(Waveform shape, double frequency, double sampleRate) noexcept;

private:
    double phase = 0.0;
};
}
