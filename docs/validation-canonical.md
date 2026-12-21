# Canonical execution validation — 20 December 2026

This branch implements the cleanup; it is not a published release.

| Check | Result |
| --- | --- |
| Common `make test` | Passed existing C++/Python suite and new contact, cross-pickup and instrument-owned-model tests. |
| Foundry `scripts/test.sh` | Passed complete suite, including control audibility, calibrated pitches, MIDI/routing, block-size consistency, profiles, canvas and canonical execution. |
| Review followups | Passed targeted migration/canonical/panel checks after fixing repeated Trim writes, interleaved recall, player timing through neighboring microphones and rebound source geometry. |
| HTML profile model | 16 checks passed; executable inline scripts parse. Native descriptor ranges/labels/choices are supplied to the embedded editor. |
| Native VST3 | Linux portable-UI VST3 build passed. This does not certify macOS/Windows DAW hosting or the OpenGL editor backend. |
| Wasm | Full engine + native editor build passed. Real WAM processor harness produced finite audio, sample-accurate MIDI, isolated instances, recall and draft audition without saved-state mutation. |
| Native/Wasm equivalence | Maximum absolute difference 0 across 25,600 stereo frames for the deterministic shared adapter fixture. |
| Native software render | Inspected execution editor; corrected long Strike label overlap and opaque pickup-lobe overlay obscuring the preview. |
| Automated browser CI | Passed real browser audio/state, native/HTML switching, concentric knobs, CC routing, MIDI, portrait/landscape layouts, profile save/reopen and ergonomics. |
| Platform packaging CI | Linux build/launch, VST3/CLAP audio/state, installers, Windows install/audio/uninstall and macOS universal packaging passed. |
| Interactive browser visual QA | Blocked by cloud-browser preview policy. Local browser CI launch was also unavailable under the executor's socket restrictions. No browser workaround used. |
| Actual Android Chrome | Not available; audio/UI acceptance remains outstanding. |

## Capture stress measurements

Two seconds of sustained playing, both physical A/B microphones on every bell, C++ build on the execution host. The first measurement uses `-O2` without fast math. These are wall-clock observations, not portable performance guarantees.

| Bells | Sample rate | Render time | Fraction of one CPU |
| --- | --- | --- | --- |
| 4 | 48 kHz | 222 ms | 11.1% |
| 13 | 48 kHz | 1,016 ms | 50.8% |
| 4 | 96 kHz | 433 ms | 21.6% |
| 13 | 96 kHz | 2,150 ms | 107.5% |

The initial cross-pickup implementation exceeded 230% for 13 bells at 48 kHz. Interleaved history, settled coefficient handling and one effective distant ray reduced that cost substantially.

Repeating with the native release flags (`-O3 -ffast-math -mtune=generic -msse -msse2 -mfpmath=sse`, plus section splitting) measured:

| Bells | Sample rate | Render time | Fraction of one CPU |
| --- | --- | --- | --- |
| 4 | 48 kHz | 200 ms | 10.0% |
| 13 | 48 kHz | 908 ms | 45.4% |
| 4 | 96 kHz | 527 ms | 26.3% |
| 13 | 96 kHz | 1,884 ms | 94.2% |

The full 13-bell/A+B/96 kHz case narrowly meets real time with native release optimization on this host, but exceeds it in the conservative build. Its limited headroom is an open release gate; these measurements do not establish deadline safety, Wasm throughput, or a supported mobile configuration.

Before a stable release: complete Android Chrome playback under UI interaction; interactive portrait, landscape and collapsed-stage review; DAW/editor acceptance; and maximum-kit capture optimization or an explicitly reviewed supported performance envelope. Passing automated CI does not complete those hardware and listening checks. Common merged first; Foundry pins the merged revision consistently in the submodule, dependency manifest and reusable build workflow.
