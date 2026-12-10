# Install and test NEXUS Engine in FL Studio on Windows

## Build and install

1. Build the x64 Release configuration using the [Windows commands](../README.md#build-on-windows-x64). Confirm the standalone app opens and can play the on-screen keyboard.
2. Copy the entire `build/windows-x64/NexusEngine_artefacts/Release/VST3/NEXUS Engine.vst3` bundle directory to `C:\Program Files\Common Files\VST3\`. Windows may request administrator permission. Preserve the bundle's `Contents` directory.
3. Start FL Studio x64. Open **Options → Manage plugins**. Enable **Verify plugins**, then click **Find installed plugins**. For a replacement build, enable **Rescan previously verified plugins** as needed.
4. Locate **NEXUS Engine** in the scan results and confirm that its type is **Synth**. Favorite it using the star, or open **Channel Rack → + → More plugins** and select it as a generator.
5. Open the channel's Piano roll, draw a few notes and play the pattern. Select oscillators and adjust the ADSR and low-pass controls. Start with the default master volume.

[Image-Line Plugin Manager documentation](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/basics_externalplugins.htm)

## Acceptance checks

| Check | Steps and expected result |
| --- | --- |
| Scan and MIDI input | Scan successfully as a VST3 instrument. A piano-roll chord and live MIDI controller each trigger clean audio. Confirm note-off, velocity, pitch bend and sustain with hardware or recorded controller events. |
| Automation | Move **Cutoff** and use **Tools → Last tweaked → Create automation clip**, or browse the wrapper's plugin parameters. Playback moves the cutoff and changes the sound. Repeat with **Master volume** and **Waveform**. |
| Project recall | Change all panel controls, save an FLP, close it, and reopen it. Check the values and the sound. Repeat with two instances set to different waveforms and tuning. |
| Offline rendering | Export WAV at 44.1 and 48 kHz. Use a chord with a long release. Choose **Leave remainder** when exporting and verify that the decay tail is present and that the WAV contains finite stereo audio. |
| Buffer and display | Try at least two audio buffer sizes. Resize the editor and test at Windows display scaling of 100% and 150%. Verify that controls remain readable, knob value editors accept typed values, and the keyboard and meter remain visible. |
