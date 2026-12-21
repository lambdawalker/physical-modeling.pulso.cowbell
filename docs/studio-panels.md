# Studio in the VST and HTML interfaces

Model opens the Studio Bodies tab; I/O opens Outputs. The five Studio tabs keep
the native grouping: Bodies, Contact, Player, Outputs and Inspect. Close returns
to the main controls. Searching temporarily shows matching public controls;
clearing the search restores the selected Studio tab.

Bodies controls radiation, sympathetic coupling, persistence and the auxiliary
damping pad. The pad has its own bell, X/Y and pressure. It is a resting object,
separate from the hand envelope in an execution profile. Shell, material and
condition controls remain in their canonical per-bell panels. Contact links to
Mallet and explains how to open a key's execution profile; it does not restore
the retired shared mass/angle/rebound controls.

Player has two-hand, alternate, humanize and profile switches; player style;
left/right strength and scatter; and left/right touch. These edit the same
parameters as the native Studio panel. Outputs uses the native Close, Overhead
and Live stage preset implementation for the selected bell, imports room WAVs,
and edits the existing Room level. The web build is stereo; output buses remain
a native Multi feature.

Inspect reads all 32 spectrum bands and peak frequency from the audio engine's
snapshot. It never treats meter outputs as editable parameters. Spectrum off
clears the display. The mode wireframe uses the native mode geometry function;
Mode and Next change that geometry, and Modes 3D enables its animation. This is
an approximate mode illustration, not a measured animation of the selected 3D
asset. Hidden panels and background tabs skip graph drawing.

The worklet's presentation metadata carries the native hidden/output flags.
Every web control list and search filters those flags before creating widgets,
including the generic WAM GUI. Hidden profile, mapping and calibration words
remain in WAM state for save/recall. Filtering them out of parameter state would
lose presets and is deliberately avoided. The Model/I/O range is also bounded
so appending future storage cannot expand its control list.

Validation includes the shared native preset/mode-geometry tests, real Wasm
save/recall tests, and `web/test-studio.cjs` inside the real-engine browser layout
suite. The browser test exercises hidden-field exclusion, auxiliary pad input,
player controls, recording presets, WAV import, live spectrum, mode animation,
mobile layout and state retention across Native/HTML switching.
