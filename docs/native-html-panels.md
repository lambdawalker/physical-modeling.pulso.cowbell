# Native / HTML panel coverage

Foundry's HTML controls use the same parameter IDs and native actions as the VST.
The recording adapter exports native knob definitions and microphone polar
geometry; it does not implement a second audio model. Internal packed words,
calibration arrays, routing data and meters stay out of generic knobs and search.

| Native area | HTML location | Behavior |
| --- | --- | --- |
| Play, Shell, Mallet, Mix, Mount, Metal | Main categories; native names; search also accepts Condition and Microphones | Existing canonical knobs, plus Reset shell |
| Player | Player → Hands and humanization | Existing global player controls and the structured Studio Player panel |
| Studio Bodies / Contact / Player / Outputs / Inspect | Model and I/O toolbar | Existing structured panels, native recording presets, imported IR, live spectrum and illustrative modes |
| Mic + FX Strip | FX → Strip | Selected bell's pickup, filter, tone, compression, reverb and echo |
| Mic + FX Mics | Mic → Mics | A/B capsules, model, pattern, orbit, distance, levels, mute, polarity, alignment and primary phase delay |
| Mic + FX Shape | FX → Shape | Transients, saturation, limiter, parametric EQ and compression |
| Mic + FX Space | Room or FX → Space | Synthetic/imported room, shared room level, reverb FX, echo and tempo sync |
| Mic + FX Compare | FX → Compare | Native per-bell A/B snapshots and All/Mics/Inserts/Space recording preset scopes |
| Groove / Arrange | Groove; More → Arrange | Preset controls, clock, tempo, fills, playback source and chain length |
| Edited steps / chain | More → Steps | Four-bell banks, sixteen steps each, native hit types, velocity/timing, eight-section chain, preset copy and MIDI export |
| Library | Library | Eight native kit slots, measured-mode import, factory modes, salsa/default kits and portable text files |
| System | More → System | DSP/peak/mode meters, MIDI learn/clear, exploded view, key height, recorded MIDI takes and groove export |
| Performance | System → Performance view | Per-bell band meters, transport and return to controls |
| Execution profiles | Ctrl-click or touch-hold a piano key | Existing canonical profile editor and independent strike/hand-motion controls |
| Model picker / piano settings / scene tools | Bell dropdown, keyboard settings, scene toolbar | Existing HTML equivalents; no extra duplicate panel |

## State and files

- Web local slots use the native editor's IndexedDB-backed home directory. They
  survive reopening and are shared by the HTML and native web views on the same
  browser and origin. They are not the desktop user's home folder.
- `kitN.txt` is produced and parsed by the native versioned kit reader, including
  its migration and all-or-nothing validation. It covers the kit, profiles,
  mappings and edited steps. It does not include recording FX.
- Measured modes use the native `fitN.txt` calibration format. Factory modes only
  disables the selected bell's measured-mode override.
- Recording presets use the native `.pulso-recording-v1-<scope>-<slot>.txt`
  format. Scope is chosen before import. A/B snapshots use the same native
  current-bell-plus-effects scope and editor-session lifetime as the VST.
- Complete web presets retain the existing WAM JSON state, including recording
  FX. The Library labels distinguish them from native kit files.
- MIDI downloads come directly from the native MIDI encoder. Browser downloads
  replace desktop drag-and-drop of MIDI files; there is no JS MIDI re-encoder.
- Kit replacement, reset and edited-pattern copy have inline confirmation.
  Failed imports leave the audio state and the previous local slot intact.

## Duplicate-control policy

The retired gesture/grip/hand-bloom/glancing/double-hit controls remain retired.
The remaining canonical lip and stick controls are grouped under Shell and
Mallet; duplicate Rebound IDs are removed from each displayed list. Native
sequencer hit labels are the existing execution mappings, not newly
introduced engine parameters. Shared friction remains in Mallet. The Contact
panel links to the existing Mallet controls and execution editor. Recording
panels reference canonical IDs; imported room level, mic placement and outputs
have no extra aliases or secondary values.

The polar plot uses the native polar-response function, including negative-lobe
color and capsule placement. System graphs unpack actual output meters. Native
body-mode visualization remains explicitly approximate.

## Verification

`scripts/test.sh` checks the native input, kit, sequencer, MIDI, execution and
canonical-parameter behavior. The Wasm worklet harness verifies actual audio
and state. `web/test-native-panels.cjs`, invoked by `web/test-layout.cjs`, covers
polar updates, A/B, scoped presets, native kit round trips, invalid-file
atomicity, steps/chains, MIDI downloads, hidden search fields and responsive
layouts. CI captures desktop, narrow portrait and landscape panel screenshots.
