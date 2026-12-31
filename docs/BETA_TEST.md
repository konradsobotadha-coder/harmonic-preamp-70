# Harmonic Preamp 70 0.5.0 beta candidate

Do not treat this as a certified release or an exact emulation. Test in a spare project, start with monitoring turned down, save a copy of the session and leave headroom. Existing DSP parameter IDs, product name and VST/AU codes are retained; new cutoff-filter and AGC parameters are appended with AU version hint 2.

## What changed

- Independent HPF (20–500 Hz) and LPF (2–20 kHz), 12 dB/oct Butterworth, with filter glyphs for all six sections. Both default off; EQ OFF bypasses them.
- SC filter range: 20 / 50 / 350 Hz; mechanical VU selector with OUT / IN / GR detents.
- Optional RMS AGC: waits 250 ms, learns from 1.5 seconds of active audio, holds a correction bounded to ±18 dB, and smoothly applies it independently of manual Output. Re-arms on tone changes. Saved estimate is recalled with the session. For dense parameter automation, disable AGC.

- Fix: PREAMP OFF now smoothly bypasses input gain as well as color and pre-trim.
- Safeguard: validate all DSP parameter ranges and nonfinite inputs; bound sample-rate initialization; precompute smoothing coefficient; report a conservative 0.25 s signal tail.
- Native wide 1820x720 five-module editor, both selectable appearances. Solid navy with thick cel contours, centralized control caps, direct scale mapping, vertical mechanical on/off and COMP/LIMIT toggles, original SAS logo, circular VU. The approved visual direction is implemented programmatically, not a flattened raster mock-up.
- CI: regression suite, sanitizer test on Linux, pluginval gate on Windows, native arm64 architecture and codesign check on macOS, independent pluginval (VST3), native in-process AU load/render smoke test, and auval (AU) gates after packaging. The macOS archives are inconclusive until the independent validation log passes.

## Test in DAW

1. Install the VST3 bundle (Windows x64: `%CommonProgramFiles%\\VST3`; macOS: `/Library/Audio/Plug-Ins/VST3`) or AU `.component` (macOS: `/Library/Audio/Plug-Ins/Components`). macOS test archives are ad-hoc signed, not notarized. Use a correctly signed/notarized build for normal distribution. Do not bypass system security if the operating system rejects a plug-in.
2. Rescan in the DAW. Confirm the vendor is Saturday Audio Solutions and the format and version are correct. Verify mono and stereo buses.
3. Insert on a test track and verify playback at 44.1, 48, 96 kHz, buffer sizes 64, 128, 512, 1024. Watch CPU and listen for dropouts, clicks, clipping, denormals. Test offline export and real-time playback.
4. Exercise every knob and switch including full bypass, wet mix zero, preamp disabled with high input gain, quick automation, parameter extremes, and COMP/LIMIT. Test each shelf/bell/cutoff filter and their independent toggles, and EQ master bypass. Test all three meter modes and input/output peak readings. Toggle AGC with sustained audio, verify the separate pilot LED is green when enabled and dark when disabled (including after automation and session recall), OFF while disabled, PAUSE during bypass, LEARN and the held trim, silence, automation, and manual Output independence. The lamp indicates the AGC setting, even with no incoming signal or while bypassed. At full bypass verify timing aligns with the reported 32 samples.
5. Save/close/reopen projects and verify state recall, automation, window sizing, two themes, knobs, toggle lamps, meter and text readouts. Test multiple instances and copy/duplicate tracks.
6. Compare loudness-matched dry/processed voice, bass, drums and mix bus. No claiming correspondence to a hardware unit without measurements.
7. Report OS/version, CPU architecture, DAW/version, format, sample rate, buffer, exact reproduction steps, expected vs actual, and crash log if any. Avoid uploading copyrighted/private session audio; a generated test tone or safe reproducible setup is sufficient.


## 0.5.0 UI regression checks
- Input and Output: fixed 1 dB integer detents, symmetric -24 to +24 dB, pointer and 0 dB at 12 o'clock. Direct entry and DAW automation retain 0.1 dB resolution. Legacy Gain Step is hidden and inactive.
- Output's normalized automation mapping changed with the expanded upper range. Check old DAW automation before replacing earlier builds.
- Verify green lamps beside each stage switch, HPF/LPF lamps extinguish when EQ is disabled, bypass indicator is lit when master processing is active, and green VU backlight with legible GR/IN/OUT modes.
- Verify native editor at default and minimum scale: no clipped scales, labels, or toggles. Original 3D knob assets are rendered from assets/render_knobs.py; the photographed concept art is not the native editor.

### Switch truth table and actual editor screenshots

The graphical switch direction, engraved position names and lamp state derive from a single tested switch-state function. PREAMP, COMP and HARM use horizontal ON-left/OFF-right; COMP/LIMIT is a separately attached horizontal mode selector. EQ, HPF and LPF use vertical IN-up/OUT-down. MASTER uses horizontal IN-left/BYPASS-right, with green showing actual master engagement (not bypass). AGC uses a pushbutton and separate lamp. The native editor test generates active, bypassed and EQ-off snapshots from the exact JUCE editor sources; it verifies component geometry, parameter attachment, gain midpoint and rendered lamp pixels. It is included in platform CI. Concept renderings are not a substitute for these screenshots or DAW tests.
