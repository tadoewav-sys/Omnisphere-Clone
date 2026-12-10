# Roadmap

| Phase | Status | Scope |
| --- | --- | --- |
| 1. Foundation | Tested on Linux x64 | CMake and JUCE targets, 16-voice instrument, virtual analog oscillators, ADSR, resonant low-pass, parameter state, editor, metering and tests |
| 2. Advanced synthesis | Not started | Unison, wavetable and sample playback, expanded filters, mono and legato modes |
| 3. Modulation | Not started | Modulation matrix, editable LFOs, macro controls and drag-and-drop assignments |
| 4. Layering | Not started | Four independent layers, layer mix and layer presets |
| 5. Granular synthesis | Not started | Grain scheduler, grain controls, display and modulation routing |
| 6. Effects | Not started | Reorderable rack, effect parameters, state and modulation |
| 7. Presets and library | Not started | Search and tagging, factory patches, user presets and sample libraries |
| 8. Refinement | Not started | Accessibility, host compatibility, optimisation and installation packages |

## Phase 1 tracking

| Feature | Status |
| --- | --- |
| Core oscillator, envelope, filter and voice pool | Tested with the DSP suite |
| MIDI processing, host parameters, automation attachments and state | Tested on Linux x64 with processor tests and pluginval |
| Resizable dark editor, waveform and stereo metering | Tested in the Linux standalone and VST3 editor |
| Linux VST3 and standalone | Tested with a Release build |
| Windows x64 build and FL Studio verification | Not started |

Next development milestone is Phase 2. Start with a sound-source interface per voice and verify unison voice accounting and gain before wiring in wavetable and sample playback.
