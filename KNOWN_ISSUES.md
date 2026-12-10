# Known issues and validation status

## Linux x64 verification

- Both Release targets built on Debian 13 with GCC 14.2.0, CMake 3.31.6, Ninja and JUCE 8.0.12.
- CTest passed the DSP and processor suites. The processor suite covers offline mode, zero-length and variable-size buffers, sample rates through 192 kHz, versioned state, and multiple instances.
- The DSP suite also passed under AddressSanitizer and UndefinedBehaviorSanitizer. Instrumentation reported zero heap operations in the processor callbacks exercised by the integration suite.
- pluginval 1.0.4 passed at strictness 10 with GUI tests enabled under Xvfb. Coverage included scan, audio processing, automation, state recall, bus configuration, and parameter fuzzing. The separate Steinberg validator was unavailable.
- The standalone editor rendered at its default and minimum sizes. On-screen note-on and note-off reached the output scope and meters through a virtual ALSA output device.

## Limitations

- A Windows x64 compiler and FL Studio are required to verify the primary DAW target, including scan, automation, project recall and offline export.
- The instrument uses 16 voices on one virtual analog layer. Its output is dual mono on a stereo bus. The preview keyboard plays one note at a time and supports dragging across keys.
- Waveform changes take effect immediately, including on held notes. Pitch bend has a fixed ±2 semitone range. There is no tempo-dependent feature in Phase 1.
- PolyBLEP and PolyBLAMP reduce aliasing. High notes still contain some folded energy, and the oscillator limits frequency to 45% of the sample rate.
- Wavetable and sample engines, modulation, granular synthesis, layer mixing, effects, and preset libraries are tracked in the roadmap.
