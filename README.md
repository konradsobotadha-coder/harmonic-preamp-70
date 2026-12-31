# Harmonic Preamp 70

**An original, open-source analog-inspired channel strip.** Version 0.5.0 — beta candidate.

A class-A-inspired preamp, four-band proportional-Q equalizer, program-dependent optical compressor/limiting mode and independently adjustable even/odd harmonic color.

> This is a behavioral approximation designed independently, not an authorized product or an exact circuit clone. No third-party commercial code, schematics, sampled impulses, model weights, hardware photos or brand assets are included. The SAS logo is original project artwork. Sound matching is an open research goal, not a claim.

## Signal flow

```
Input → Class-A-inspired preamp → HPF / 4-band EQ / LPF → Opto dynamics → Harmonic matrix
                + trim         (shelf/bell/bell/shelf)         (even / odd)
      → latency-aligned wet/dry mix → optional AGC → output trim → Out
```

- **Preamp:** input trim, drive, trim after the nonlinear stage; asymmetric broadband soft saturation with low-frequency transformer-like coloration.
- **EQ:** four adjustable points, ±15 dB each. Low and high shelves, two proportional-Q bells with overlapping frequency ranges, plus independently switchable 12 dB/oct Butterworth HPF (20–500 Hz) and LPF (2–20 kHz). EQ bypass also bypasses the cutoff filters; the new filters default to off.
- **Opto:** stereo-linked gain reduction, two-stage program-dependent release, makeup, high-pass sidechain (20–350 Hz, scale midpoint 50 Hz) and Compress/Limit modes. Limit is a higher-ratio leveling mode, **not** a true-peak or brickwall limiter.
- **Harmonic Matrix:** independent even and odd nonlinear residuals plus Blend. H2/H3 are the dominant target characteristics on tones, not literal isolated harmonics in complex audio.
- **Mix/output:** latency-matched parallel processing; metering in dBFS and gain reduction. Optional AGC learns a bounded RMS level correction after control changes (250 ms settling, 1.5 s active signal measurement), then holds it with a smooth gain transition. Output trim remains manual and independent. AGC is off by default; it is not a limiter or a continuous gain rider.
- **Gain detents:** fixed 1 dB steps on both Input Gain and Output, symmetric −24 to +24 dB with 0 dB at the top. Drag, wheel and arrow keys use integer detents; exact numeric entry and automation retain 0.1 dB resolution. The legacy Gain Step parameter remains in the parameter list for compatibility but is no longer used. **Output automation compatibility:** the expanded output range changes normalized automation mapping; verify existing sessions and automation before replacing the previous version.
- **4× fixed oversampling:** polyphase FIR interpolation and decimation, 32 base-rate samples of latency reported to the host. No allocation, locks or UI calls in the DSP path. Efficient control-rate coefficient updates.
- **Two original UI modes**, selectable and saved with the DAW session: Hardware (anodized navy chassis, realistic directional shading and three original mechanical knob geometries) and Cel Shading (same physical geometry, ink outlines and hard lighting facets). Hardware is the default for new instances; existing theme selections are recalled. The 1820 × 720 editor has five modules, solid navy panels with no halftone texture, concentric knobs, actual parameter scales, labelled two-position toggles, filter-response glyphs, three-position meter selector and illuminated AGC button with a separate green enabled-state pilot LED and the Saturday Audio Solutions logo. Same controls, same audio.
- **Analog-style moving-coil meter:** amber circular dial, selectable OUT VU, IN VU, or gain reduction. RMS VU approximation calibrated to 0 VU = −18 dBFS RMS, nominal ~300 ms settling; numerical input/output peaks also provided. Not a certified broadcast VU instrument.
- Mono and stereo, 32-bit floating-point processing. Double-precision biquad state; stereo dynamics linkage.

The 0.2.0 [hardware](docs/hardware-preview.png) and [cel shading](docs/cel-shading-preview.png) previews are archived design sketches, not screenshots of the 0.4.0 editor. The 0.5.0 native editor has a graphite faceplate, wider four-band EQ, separate filter row, original 3D-rendered hardware knobs, green VU backlight and module state lamps. The full photographic mockups are separate design concepts, not native screenshots. See [beta test checklist](docs/BETA_TEST.md).

## Builds

| Platform | Plug-in formats | Status |
| --- | --- | --- |
| Windows x64 | VST3 | 0.4.0 pluginval passed; 0.5.0 platform CI validation pending |
| macOS Apple Silicon | Native arm64 VST3, AU (.component) | 0.4.0 native compilation, VST3 pluginval and in-process AU smoke tests passed; Apple auval could not discover the AU. 0.5.0 platform validation pending. |
| Windows | AU | Not supported by the format/platform |
| VST2 | — | Not included |

The build uses C++17, CMake 3.22+ and JUCE 8.0.12 (AGPL option). GitHub Actions builds Windows on each normal push; the GitHub macOS runner can be requested on manual dispatch. The 0.2.0 Windows build passed and produced a VST3 artifact. CircleCI previously built universal test bundles. This beta targets Apple Silicon (arm64) natively, uses bundle discovery, reads CFBundleExecutable, verifies architecture and an ad-hoc signature, archives both bundles, and runs separate native pluginval and auval gates plus an independent in-process AU load/render check. CI validators time out explicitly rather than hanging indefinitely; timeouts or failed scans are not counted as passes. Windows now gates the beta on pluginval 1.0.4 at strictness 5. CI logs determine validation status, not the existence of an archive. No commercial signing certificates or notarization credentials are included.

### Optional CircleCI fallback (macOS)

The opt-in `.circleci/config.yml` builds native Apple Silicon VST3 and AU using Xcode 16.4.0 on an M4 Pro macOS runner. It is disabled on normal pipelines. Connect this repository in CircleCI and trigger the pipeline with boolean parameter `run_macos: true` only if a macOS runner is unavailable via GitHub. Verify the account's plan and credit availability first: this resource class may consume paid credits. See [CircleCI macOS executor documentation](https://circleci.com/docs/guides/execute/using-macos/).

### Local build

Install Git, CMake and Visual Studio 2022 with Desktop development with C++ (Windows) or Xcode with command line tools (macOS). Internet access is needed for the pinned JUCE dependency.

Windows:
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

macOS:
```sh
cmake -S . -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Bundles should be under `build/HarmonicPreamp70_artefacts/Release/`. Copy VST3 bundles to the OS VST3 folder and AU components to the macOS Components folder, then rescan in the DAW. macOS distributed binaries need appropriate signing/notarization for normal installation; the CI uses an ad-hoc signature for testing only.

### DSP-only test

The DSP core is testable without JUCE or a GUI:
```sh
cmake -S . -B build-core -DEMBER_BUILD_PLUGIN=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-core
ctest --test-dir build-core --output-on-failure
# Alternative using standard C++:
c++ -std=c++17 -O3 -ISource tests/DspTests.cpp -o hp70-tests
./hp70-tests
```

See [DSP design and tuning](docs/DSP.md) and [initial tests](docs/TESTS.md). Review the [beta checklist](docs/BETA_TEST.md) before opening a production session.

## Suggested starting points (not matched measured presets)

- **Vocal:** Drive 20–35%, Reduction 35–55%, even 15–30%, odd 0–10%, Harmonic Blend 20–40%, compensate output.
- **Bass:** Drive 25–45%, Reduction 35–60%, odd 10–30%, Blend 20–35%; adjust sidechain HP cautiously.
- **Mix bus:** Drive 5–15%, choose modest gain reduction, Harmonic Blend 5–15%, wet mix to taste.

Set input before altering drive, judge with level matching, and leave headroom. It is possible to exceed 0 dBFS with makeup/output gain. The optical Limit mode is not protection against digital clipping.

## Licensing and contribution

The original source and design previews are licensed under **AGPL-3.0-or-later**. JUCE is fetched separately under its AGPLv3 option; build products also include its independently licensed dependencies and applicable notices. The complete corresponding source and build instructions must accompany redistributed binaries as required by the license. The project makes no claim of affiliation with any hardware or software trademark owner.

Please submit listening notes, repeatable measurements and proposed changes as issues or pull requests. Do not upload proprietary DSP, reverse-engineered binaries, commercial IRs or trademarked visual assets without documented permission. See [CONTRIBUTING.md](CONTRIBUTING.md).

## Acknowledgments and sources

The public descriptive material listed in [DSP.md](docs/DSP.md) informed performance goals only. The original implementation uses generic mathematical techniques rather than any manufacturer's circuit design.

