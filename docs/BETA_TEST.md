# Harmonic Preamp 70 0.3.0 beta candidate

Do not treat this as a certified release or an exact emulation. Test in a spare project, start with monitoring turned down, save a copy of the session and leave headroom. DSP parameter IDs, product name and VST/AU codes are unchanged from 0.2.0.

## What changed

- Fix: PREAMP OFF now smoothly bypasses input gain as well as color and pre-trim.
- Safeguard: validate all DSP parameter ranges and nonfinite inputs; bound sample-rate initialization; precompute smoothing coefficient; report a conservative 0.25 s signal tail.
- Native wide 1600x720 five-module editor, both selectable appearances. Solid navy with thick cel contours, centralized control caps, direct scale mapping, vertical mechanical on/off and COMP/LIMIT toggles, original SAS logo, circular VU. The approved visual direction is implemented programmatically, not a flattened raster mock-up.
- CI: regression suite, sanitizer test on Linux, pluginval gate on Windows, universal architecture and codesign check on macOS, auval gate after packaging. The macOS archives are inconclusive until the independent validation log passes.

## Test in DAW

1. Install the VST3 bundle (Windows x64: `%CommonProgramFiles%\\VST3`; macOS: `/Library/Audio/Plug-Ins/VST3`) or AU `.component` (macOS: `/Library/Audio/Plug-Ins/Components`). macOS test archives are ad-hoc signed, not notarized. Use a correctly signed/notarized build for normal distribution. Do not bypass system security if the operating system rejects a plug-in.
2. Rescan in the DAW. Confirm the vendor is Saturday Audio Solutions and the format and version are correct. Verify mono and stereo buses.
3. Insert on a test track and verify playback at 44.1, 48, 96 kHz, buffer sizes 64, 128, 512, 1024. Watch CPU and listen for dropouts, clicks, clipping, denormals. Test offline export and real-time playback.
4. Exercise every knob and switch including full bypass, wet mix zero, preamp disabled with high input gain, quick automation, parameter extremes, and COMP/LIMIT. Test meter mode and input/output peak readings. At full bypass verify timing aligns with the reported 32 samples.
5. Save/close/reopen projects and verify state recall, automation, window sizing, two themes, knobs, toggle lamps, meter and text readouts. Test multiple instances and copy/duplicate tracks.
6. Compare loudness-matched dry/processed voice, bass, drums and mix bus. No claiming correspondence to a hardware unit without measurements.
7. Report OS/version, CPU architecture, DAW/version, format, sample rate, buffer, exact reproduction steps, expected vs actual, and crash log if any. Avoid uploading copyrighted/private session audio; a generated test tone or safe reproducible setup is sufficient.
