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
| Browser visual QA | Blocked by cloud-browser preview policy. Local browser CI launch was also unavailable under the executor's socket restrictions. No browser workaround used. |
| Actual Android Chrome | Not available; audio/UI acceptance remains outstanding. |

## Capture stress measurements

Two seconds of sustained playing, both physical A/B microphones on every bell, optimized C++ build on the execution host. These are wall-clock observations, not portable performance guarantees.

| Bells | Sample rate | Render time | Fraction of one CPU |
| --- | --- | --- | --- |
| 4 | 48 kHz | 222 ms | 11.1% |
| 13 | 48 kHz | 1,016 ms | 50.8% |
| 4 | 96 kHz | 433 ms | 21.6% |
| 13 | 96 kHz | 2,150 ms | 107.5% |

The initial cross-pickup implementation exceeded 230% for 13 bells at 48 kHz. Interleaved history, settled coefficient handling and one effective distant ray reduced that cost substantially. The full 13-bell/A+B/96 kHz case still exceeds real-time on this host and is an open release blocker. Do not describe that configuration as supported in real time based on this branch.

Before release: complete Android Chrome playback under UI interaction; portrait, landscape and collapsed-stage review; DAW/platform builds; and maximum-kit capture optimization or an explicitly reviewed supported performance envelope. Keep the PR in draft until these gates are resolved. Common must merge first; Foundry pins its reviewed commit in both the submodule and dependency manifest.
