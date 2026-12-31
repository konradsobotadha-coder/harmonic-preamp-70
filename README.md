# Harmonic Preamp 70

**Harmonic Preamp 70 v0.5.0 Beta** — an original, open-source analog-inspired channel strip, ready for controlled DAW testing.

**Windows x64 VST3: validated · macOS Apple Silicon AU: validated · AGPL-3.0-or-later**

A class-A-inspired preamp, four-band proportional-Q equalizer, program-dependent optical compressor/limiting mode and independently adjustable even/odd harmonic color.

> This is a behavioral approximation designed independently, not an authorized product or an exact circuit clone. No third-party commercial code, schematics, sampled impulses, model weights, hardware photos or brand assets are included. The SAS logo is original project artwork. Sound matching is an open research goal, not a claim.

## 0.5.0 Beta — downloads and validation

**[Download the official 0.5.0 Beta prerelease](https://github.com/konradsobotadha-coder/harmonic-preamp-70/releases/tag/v0.5.0-beta)**. Published on 31 December 2026 after the same source revision passed both platform validators.

The beta is built from [commit `3866a51`](https://github.com/konradsobotadha-coder/harmonic-preamp-70/commit/3866a513d9f7a4c2eb94ddc4281d5612984e7593). The Windows binary and DSP tests passed on GitHub Actions; the native macOS AU passed on CircleCI using an Apple Silicon runner. The same source revision was tested on both platforms.

| Platform | Beta package | Validation |
| --- | --- | --- |
| Windows x64 | [Download VST3 ZIP](https://github.com/konradsobotadha-coder/harmonic-preamp-70/releases/download/v0.5.0-beta/HP70-0.5.0-beta-Windows-x64-VST3.zip) | PASS — pluginval 1.0.4, strictness 5; native editor smoke |
| macOS Apple Silicon | [Download AU ZIP](https://github.com/konradsobotadha-coder/harmonic-preamp-70/releases/download/v0.5.0-beta/HP70-0.5.0-beta-macOS-AppleSilicon-AU.zip) | PASS — Apple `auval` (exit 0, `AU VALIDATION SUCCEEDED`), native editor and in-process render |

- [GitHub Actions — Windows and DSP validation](https://github.com/konradsobotadha-coder/harmonic-preamp-70/actions/runs/53039788817)
- [CircleCI — macOS AU validation and artifacts](https://app.circleci.com/pipelines/github/konradsobotadha-coder/harmonic-preamp-70/27/workflows/2e786b86-f1db-4d5e-b30c-82e391289c47/jobs/8/artifacts)
- [Apple auval log](https://output.circle-artifacts.com/output/job/3a98fb91-c12a-4705-ad34-fd95d1b5984d/artifacts/0/validation/auval.log) · [AU load/render log](https://output.circle-artifacts.com/output/job/3a98fb91-c12a-4705-ad34-fd95d1b5984d/artifacts/0/validation/au-smoke.log)
- [Corresponding project source ZIP](https://github.com/konradsobotadha-coder/harmonic-preamp-70/releases/download/v0.5.0-beta/HP70-corresponding-project-source.zip) (also included in the Windows ZIP) · [SHA256SUMS.txt](https://github.com/konradsobotadha-coder/harmonic-preamp-70/releases/download/v0.5.0-beta/SHA256SUMS.txt).
- [Native editor screenshot from the validated macOS build](https://output.circle-artifacts.com/output/job/3a98fb91-c12a-4705-ad34-fd95d1b5984d/artifacts/0/native-editor/native-editor-reference.png)

The prerelease assets above are persistent GitHub Release downloads and have the same SHA-256 digests as the original validated CI ZIPs. CI logs/artifacts may expire or require sign-in. The [publication workflow](https://github.com/konradsobotadha-coder/harmonic-preamp-70/actions/runs/53041319677) independently verified the source revision, GitHub validation results, Apple auval/renderer evidence and both hashes before publishing.

**SHA-256 of the verified beta ZIPs**

```text
e159c8c306e8d1be64e91026b020f9ee68e483e3db0966d9090861dac1889ae7  Windows x64 VST3
223a9aef681c61b4fe5647dbd59c3695ba87b3fdbc125d56e5579085f89a1a21  Mac Apple Silicon AU
```

DSP regression tests and AddressSanitizer/UndefinedBehaviorSanitizer passed. The native AU rendered stereo at 48 kHz / 128 samples and 96 kHz / 512 samples; reported latency was 32 samples. Both platform builds passed the native editor tests, including the approved switch directions and artwork checks.

**Beta limitations:** manual DAW compatibility, long-session stability, listening tests and automation/session recall in real hosts still need testing. The AU is ad-hoc signed for testing, not notarized. Windows VST3 is x64; AU is Apple Silicon arm64. Intel macOS, macOS VST3, VST2 and AAX are not included. Test copies on non-production sessions first.

### 0.5.0 Beta highlights

- Final original photographic hardware panel: brushed EQ, dark preamp/comp/master panels, weathered olive-gray Harmonics, preserved lettering, green VU and indicators.
- Correct horizontal large toggle travel and vertical HPF/EQ/LPF selectors; original control geometry and state restoration.
- Four-band EQ with independent HPF/LPF, optical compression/leveling mode, separate even/odd harmonic intensity and blend.
- Detented input and output controls, fixed 4× oversampling, latency-aligned mix, optional AGC and three meter modes.
- Cross-platform automated verification, including native ARM64 AU registration and the official Apple validator.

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
- **Two original UI modes**, selectable and saved with the DAW session. The default 1536 × 591 photographic Hardware panel is the user-approved design: black hardware modules, light brushed EQ, weathered olive-gray HARMONICS faceplate, green VU backlight, original lettering and photographed rotating controls. The four large toggle levers travel strictly left/right. The HPF/EQ/LPF selectors travel vertically. Right-click the footer to select the alternate Cel Shading appearance. Same controls, same audio.
- **Analog-style moving-coil meter:** green rectangular dial on the Hardware skin, selectable OUT VU, IN VU, or gain reduction. RMS VU approximation calibrated to 0 VU = −18 dBFS RMS, nominal ~300 ms settling. Not a certified broadcast VU instrument.
- Mono and stereo, 32-bit floating-point processing. Double-precision biquad state; stereo dynamics linkage.

The 0.2.0 [hardware](docs/hardware-preview.png) and [cel shading](docs/cel-shading-preview.png) previews are archived design sketches. The approved Hardware panel uses the original photographic asset with real control attachments, not a static mockup. Platform CI produces current native editor screenshots and includes them alongside validation logs. See the [design review](docs/PANEL_APPROVAL.md), [beta test checklist](docs/BETA_TEST.md) and [Polish beta checklist](docs/BETA_TEST_PL.md).

## Builds

| Platform | Plug-in formats | Status |
| --- | --- | --- |
| Windows x64 | VST3 | 0.5.0 Beta validated — GitHub Actions |
| macOS Apple Silicon | Native arm64 AU (.component) only | 0.5.0 Beta validated — CircleCI, native arm64 + auval + renderer |
| Windows | AU | Not supported by the format/platform |
| VST2 | — | Not included |

The build uses C++17, CMake 3.22+ and JUCE 8.0.12 (AGPL option). GitHub Actions builds Windows on each normal push; the standard GitHub macOS runner is requested by the beta build marker or manual dispatch. CircleCI is the validated macOS fallback when the GitHub-hosted arm64 runner is unavailable. This beta targets Apple Silicon (arm64) natively, uses per-user component installation and controlled registrar rescan if the initial discovery fails, reads CFBundleExecutable, verifies architecture and an ad-hoc signature, archives only the AU bundle, and runs independent native in-process AU load/render and auval gates. CI validators time out explicitly rather than hanging indefinitely; timeouts or failed scans are not counted as passes. Windows now gates the beta on pluginval 1.0.4 at strictness 5. CI logs determine validation status, not the existence of an archive. No commercial signing certificates or notarization credentials are included. The validated beta is ready for DAW testing after DSP, Windows and macOS checks pass on the same approved source revision; the existing automated GitHub prerelease job retains its strict all-jobs gate. No failing, untested or timed-out build is advertised as validated.

### Optional CircleCI fallback (macOS)

The opt-in `.circleci/config.yml` builds native Apple Silicon AU only using Xcode 16.4.0 on an M4 Pro macOS runner. It is disabled on normal pipelines. Connect this repository in CircleCI and trigger the pipeline with boolean parameter `run_macos: true` only if a macOS runner is unavailable via GitHub. Verify the account's plan and credit availability first: this resource class may consume paid credits. See [CircleCI macOS executor documentation](https://circleci.com/docs/guides/execute/using-macos/).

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

Bundles should be under `build/HarmonicPreamp70_artefacts/Release/`. Copy Windows VST3 bundles to the Windows VST3 folder and macOS AU components to the macOS Components folder, then rescan in the DAW. macOS distributed binaries need appropriate signing/notarization for normal installation; the CI uses an ad-hoc signature for testing only.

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

