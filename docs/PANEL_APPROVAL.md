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
DSP/host/platform tests. Until the user approves an actual native-editor
snapshot, commitments containing only the build-macOS marker are testing
candidates, not release candidates.

## HARMONICS finish revision

At the user's request the HARMONICS module alone has a pronounced, deterministic
layer of clustered oxide, flaking corrosion and irregular metal scuffs applied to bare dark metal. The original photograph
remains the embedded source. The title, rule, scale numerals, legends,
fasteners, controls, lamps, surrounding rim and every other module are
protected by a measured mask and original-pixel luminance guard. The mask
feathers the patina inward; scratches have individuated curvature, intermittent
exposed metal, variable width and recessed shadows. The editor
smoke test checks the actual native protected pixels and the exact localized
texture against the original. No DSP or parameter geometry changes.
