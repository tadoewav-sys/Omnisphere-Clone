# NEXUS Engine development

- Read `ROADMAP.md` and `ARCHITECTURE.md` before expanding the engine. Implement and verify one milestone at a time.
- Keep DSP and voice management independent of JUCE. Keep host integration in the processor and parameter model and interface code in `Source/UI`.
- Keep allocations, locks, file I/O, logs, and UI calls out of the audio callback. Preallocate DSP state and use bounded queues or lock-free atomics for communication with the editor.
- Preserve released parameter IDs, units, ranges, choice order, plugin IDs, and state compatibility. Document state migrations alongside code and exercise them in the processor tests.
- Keep product display strings and build version in `cmake/Product.cmake`.
- Build the standalone and VST3 targets, run CTest, and validate the VST3 bundle when the environment provides a host or validator. Record the platform and distinguish tests in a generic VST3 host from tests performed in FL Studio.
- Update `README.md`, `ROADMAP.md`, `ARCHITECTURE.md`, `CHANGELOG.md`, and `KNOWN_ISSUES.md` when a milestone changes their content.
