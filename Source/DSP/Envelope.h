#pragma once

namespace nexus::dsp
{
struct Adsr
{
    float attack = 0.009f;
    float decay = 0.28f;
    float sustain = 0.66f;
    float release = 0.36f;
};

class Envelope
{
public:
    void reset() noexcept;
    void noteOn(const Adsr&, double sampleRate) noexcept;
    void noteOff(const Adsr&, double sampleRate) noexcept;
    [[nodiscard]] float next(const Adsr&, double sampleRate) noexcept;
    [[nodiscard]] bool active() const noexcept { return stage != Stage::idle; }
    [[nodiscard]] bool releasing() const noexcept { return stage == Stage::release; }
    [[nodiscard]] float level() const noexcept { return value; }

private:
    enum class Stage { idle, attack, decay, sustain, release };
    void begin(Stage, float target, float seconds, double sampleRate) noexcept;

    Stage stage = Stage::idle;
    double increment = 0.0;
    double current = 0.0;
    float value = 0.0f;
    float target = 0.0f;
    int remaining = 0;
};
}
