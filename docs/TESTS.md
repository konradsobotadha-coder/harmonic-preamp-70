# Initial DSP verification

The standalone core was compiled and executed on a Linux x86_64 workspace with g++ in release mode. No JUCE dependency was needed.

```
PASS Dry path exact and latency matched    0.00000
PASS Wet impulse peak at latency           32.00000
PASS Flat 1 kHz gain (dB)                  0.00021
PASS Baseband 18 kHz gain (dB)             -0.00181
PASS EQ +9 dB at 1 kHz                     9.00021
PASS EQ -9 dB at 1 kHz                     -8.99979
PASS Even mode produces H2                 0.05029
PASS Odd mode produces H3                  0.00688
PASS Odd mode no steady DC                 0.00000
PASS 17 kHz H2 alias rejection (dBc)       -101.91866
PASS Even mode no steady DC                0.00000
PASS Opto long tone reduction (dB)         21.51743
PASS Opto release tail after 2.1 s (dB)    4.33139
PASS Limit gives greater reduction (dB)    30.66335
PASS Linked stereo gain stays matched      0.00000
PASS Finite automation 44.1/48/96/192k     64.00000
PASS VU 300 ms settling (VU)               -0.45767
PASS VU calibration at -18 dBFS RMS        -0.00000
INFO DSP throughput: 10.37332x real time, stereo 48 kHz on this host
```

This benchmark is a rough single-thread throughput measurement, not a DAW CPU report. Host performance, compiler and sample rate affect results. Extreme settings in the stress test can exceed digital full scale; the finite-value ceiling is defensive numerical protection, not an audio limiter.

The plug-in is not built locally because this environment lacks the platform SDKs. The 0.1.0 Windows VST3 CI build succeeded and generated a downloadable artifact; macOS universal VST3 and AU compiled on CircleCI but the architecture verification command failed before packaging. The 0.2.0 UI and VU changes require a new platform build. DAW listening and GUI inspection remain outstanding.
