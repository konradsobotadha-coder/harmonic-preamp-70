# DSP implementation and research targets

The code is a first-pass **black-box behavioral design**, not a component model, and does not include proprietary source material. The names of reference hardware below identify sonic targets only. Their respective owners have no affiliation with this project.

## Design choices

| Stage | Implementation | Intent |
| --- | --- | --- |
| Input | -24 to +24 dB trim | Establish level before nonlinear stages |
| Preamp | DC-corrected biased tanh transfer, low-band soft core residual around 155 Hz, residual damping at 18 kHz | Increasing asymmetric color and gentle peak rounding with drive |
| EQ | Four cascaded digital biquads, low/high shelves, variable Q on the two bells: Q=0.55+0.085×abs(gainDb) | Broad gentle corrections and progressively tighter strong corrections |
| Opto | Shared stereo high-passed peak detector, soft knee, feed-forward gain computer, 10 ms fast attack, ~65 ms fast release, slower memory tail (1–7.5 sec) | Leveling with program-dependent recovery; Compress ratio 3:1, Limit 20:1 nominal |
| Matrix | Even residual of bounded squared waveform (8 Hz DC removal) and odd soft-transfer residual; separate amounts and master blend | Harmonic color adjustable separately from preamp and gain reduction |
| Output | aligned dry/wet blend, output level and host bypass | Level-matched comparison, parallel processing |

All stages are processed at 4× an engine's host sample rate. The 129-tap Blackman-windowed sinc FIR interpolator and decimator have a combined delay of 32 base-rate samples. Coefficient updates occur only during parameter changes, at control rate; unchanged individual bands are cached, and FIR dot products use four independent accumulator chains without fast-math; parameters are smoothed over ~18 ms. IIR history and FIR storage are fixed-size. The core is independent of JUCE. The processor wrapper handles automation, transport state and latency reporting.

### Reference goals (publicly described characteristics, not transferred code)

- [AMS Neve 1073 overview](https://www.ams-neve.com/outboard/1073-range/1073-mic-preamp-equaliser/) — discrete class-A gain-stage behavior and transformer-associated coloration. The actual transformer construction is not used. No proprietary circuit topology or values have been reproduced.
- [Universal Audio: a history of the LA-2A](https://help.uaudio.com/hc/en-us/articles/215779663-A-History-of-the-Teletronix-LA-2A-Leveling-Amplifier) — program-dependent multistage attenuation recovery is the inspiration; timing and ratios in HP70 are our own starting points.
- [Harrison 32Classic console user manual](https://harrisonaudio.com/assets/uploads/downloads/32Classic_manual_v8.0.pdf) — four overlapping frequency bands and proportional-Q bell concept. No circuit or commercial code was copied.
- [W3C Audio EQ Cookbook](https://www.w3.org/TR/audio-eq-cookbook/) — mathematical relationships used to implement common digital EQ filters independently.
- [JUCE 8.0.12](https://github.com/juce-framework/JUCE/releases/tag/8.0.12) — framework pinned to a release tag, used via the AGPLv3 option.
- [Steinberg VST3 SDK](https://github.com/steinbergmedia/vst3sdk) — SDK license and trademark guidance. JUCE 8.0.12 includes VST3 SDK 3.8 compatibility; review its bundled component notices when distributing.
- [GNU AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html) — project licensing.

A publicly viewable patent is **not** necessarily a license to practice an invention. No third-party patent is deliberately implemented here. This is not a freedom-to-operate legal opinion or a comprehensive patent search. Verify licenses, patent claims, countries and expiration before relying on any external patented method or adding external code.

## Measurement and tuning roadmap

1. Build on Windows and macOS; inspect the GUI at high DPI and minimum window size; verify parameter automation and state recalls.
2. Run Apple auval and a VST3 validation host; test mono/stereo in multiple DAWs, offline render, sample rate changes and varying block sizes.
3. Render synthetic sine sweeps, multitone, step and burst tests; compare THD (H2–H8) versus input level, transfer curves, frequency responses and opto release after short vs sustained bursts.
4. Tune reference characteristics with legally sourced, authorized measurements or recordings; record explicit sample rate, calibration and reference chain. No claim of identical tone without comparative data.
5. Blind A/B at matched loudness with speech, bass and drums; refine preamp bias, low-band nonlinear strength, post saturation EQ, and detector memory independently.
6. Profile CPU across plugin instances and sample rates, check intersample alias products, consider additional quality mode only if a verified benefit outweighs complexity.

## Initial limitations

- No actual hardware measurements or manufacturer-provided impulse responses; tone matching is not verified.
- Limit uses a high compression ratio, not a brickwall limiter; levels can exceed full scale.
- The FIR oversampling path has small near-Nyquist response differences relative to dry. Tests confirm 18 kHz response at 48 kHz is very close to flat, not universal transparency at every rate.
- Fixed 4× oversampling; no low-resource switch yet, no numerical double-processing host path, no true-peak meter.
- No pluginval results yet. The redesigned GUI features the same geometry in two shading styles; it has not yet been validated in a running DAW. The displayed VU response is an RMS-based visual approximation, not an instrument certification.

