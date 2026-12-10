# Architecture

## Signal flow

```text
Host MIDI  → sample offsets → voice allocator → 16 fixed voices
Editor MIDI → preview queue ↗                  oscillator → low-pass → ADSR × velocity
                                                               ↓
                                   summed voices → smoothed master gain → stereo output
                                                               ↓
                                                      scope and peak telemetry
```

Phase 1 uses a single voice engine. It is the DSP building block for a future layer. The processor owns host buses, MIDI decoding, parameter snapshots, and plugin state. The DSP library has no JUCE dependency. It can be reused inside multiple independently configured layers when the project reaches Phase 4.

## Pitch, filtering, and voice state

- Oscillators use a double-precision phase accumulator. Local PolyBLEP corrections soften saw and square discontinuities. A PolyBLAMP correction softens triangle corners. The maximum phase increment is 0.45 cycles per sample.
- A two-pole, topology-preserving state-variable filter maintains separate integrator history for each voice. All voices share the coefficients. Cutoff prewarping stops at 45% of the sample rate, and resonance scales from Butterworth Q to Q=6.
- ADSR attack, decay, and release are sample-counted linear stages. Segment timing is read at stage entry and sustain follows automation with a short slew. A 12 ms ramp smooths cutoff, resonance, pitch, pitch bend and master volume.
- The allocator fills inactive slots, then replaces the quietest releasing voice, then the oldest held or sustained voice. A 3 ms fade from the outgoing voice's last contribution reduces the stealing transient. MIDI channels hold independent pitch bend and sustain state. The editor has its own preview channel.
- Voices mix with fixed headroom. A continuous soft knee above 0.8 sample amplitude bounds the master output below full scale. The same signal feeds both channels.

## State and threading

`Parameters` owns the AudioProcessorValueTreeState and fixed pointers to its atomic values. The audio thread reads them once per block. Sliders and waveform buttons use JUCE parameter attachments for host automation gestures.

Host snapshots use JUCE binary XML with a `NexusEngineState` root and `schema="1"`. The loader checks the version and validates all Phase 1 parameter values, including type conversion, ranges, duplicates and missing values. Loaders for later schemas should perform explicit migrations and preserve the existing parameter IDs and units. Voice states, meters and preview notes are transient.

Host events are decoded directly from the MIDI buffer, including the sample offset. The preview keyboard sends short note events through a bounded single-producer/single-consumer queue. The editor renders telemetry from atomic peak and voice counters and a decimated ring of atomic samples. The audio callback uses fixed storage and never touches the editor or the ValueTree.

## Platform boundary

JUCE wraps the same processor and editor for VST3 and standalone. CMake supplies product identity through `cmake/Product.cmake`. The code uses portable C++20 and JUCE APIs. Windows x64 is the primary release platform. macOS build, signing, and host acceptance are future verification tasks.
