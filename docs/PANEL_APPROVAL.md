# Approved photographic hardware panel — design review

The Hardware skin uses the user-supplied 1536 × 591 photographic panel,
converted from WebP to lossless PNG without resampling. The actual asset is
`assets/approved_panel.png`, not a newly generated interpretation. Engraving,
proportions, faceplate finish, fasteners, footer and scale marks are retained.

Each original knob body is clipped and rotated about its measured centre,
independently attached to the existing host parameter. Hover/drag shows the
live numeric value; right-click on a knob allows exact entry. Input and output
retain 1 dB drag/wheel/keyboard detents. The legacy Cel Shading theme is still
available from a right-click on the footer (and its existing session parameter).

Switch geometry:

* PREAMP, COMP/LIMIT, COMP ON/OFF, HARMONICS and MASTER IN/BYPASS:
  strictly horizontal left/right travel (both lever-tip centres share the
  socket Y coordinate, never diagonally up-left or up-right); distinct COMP
  sockets. The four large switches sample the original photographed brass
  shaft onto this axis over their fixed reconstructed mounts.
* HPF, EQ and LPF: vertical up/down travel.
* AGC: square push button with a separate status lamp.
* GR/IN/OUT: three-position mechanical meter selector (host parameter order
  unchanged). The moving needle reflects the real processor VU/GR values.
* The illuminated and unlit pilot lenses derive from the approved asset;
  lamp states follow the actual parameter states, including EQ gating and
  master IN/BYPASS inversion.
* MASTER output is -24..+24 dB with physical 0 dB at the top.

Dynamic controls, the corrected IN/BYPASS engraving and the moving needle
necessarily differ from the static source at non-reference values. A native
editor smoke test renders the reference state, all-on, bypassed and EQ-off
states and verifies separate sockets, lamp states, control geometry,
movement, horizontal lever-tip direction and fixed off-axis pixels, and
matching static source pixels outside moving elements.

The release job requires explicit visual approval in addition to passing
DSP/host/platform tests. The accepted design is now the beta visual baseline. Native editor regression
checks and platform/host validation must pass before publishing it.

## HARMONICS finish revision

The user approved a separate, original photoreal weathered olive-gray enamel
material with reddish-brown corrosion, chipped paint, scratches, drips and
abrasions. It is embedded at the measured 207 × 502 pixel faceplate size as
`assets/harmonics_olive_enamel.png`. Only the HARMONICS plate receives the
new material; the reference photograph remains unchanged. Original title,
scale marks and legends are retained without re-typesetting. Bright ink cores
and original hardware pixels are protected; only antialiased glyph edges
and contact shadows are recomposited against the olive enamel. The four
fasteners, outer rim, knobs, horizontally travelling toggle, lamp and all
other modules retain their existing construction, bounds and parameter states.
The native-editor smoke test checks the protected static pixels, the
localized material and both horizontal lever positions. No DSP or parameter
changes. The user accepted the complete updated appearance as the final beta design on 2026-12-31. The actual native editor regression tests on both target platforms remain mandatory before the beta can be published.
