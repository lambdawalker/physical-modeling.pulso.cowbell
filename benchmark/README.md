# Foundry · reference comparison

Lower distances indicate a closer match. A negative change is an improvement.
Measured 2026-12-26T23:56:51.120068+00:00 · source `c9dda1e29a3c` · plug-in SHA-256 `c2b6241d0e55f748cdbff34f3622be9326cf0e0cf10a8b52417d06e27a899aa5`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| provisional | 16 | 0.2571 | 0.2571 | +0.0000 | 0.2878 | 0.2659 | 2.41 |

## Strokes

144 private takes at velocities 43, 85 and 113. Sorted by distance, largest first. The baseline records the factory stereo mix and the parameters in the mapping. A provisional stroke is a candidate match. Confirm its gesture before adjusting the sound.

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| timbales-set-3 | 79 | Mambo bell | 62 | Mambo 3 body | provisional | 0.3701 | +0.0000 | 1921 → 608 | 25 → 45 | 0.3112 | 0.0937 |
| hand-percussions-set-5 | 91 | Cha Cha Bell 2 | 62 | Cha Cha 2 body | provisional | 0.3432 | +0.0000 | 2745 → 2535 | 25 → 15 | 0.0977 | 0.0460 |
| hand-percussions-set-7 | 91 | Bongo Bell 1 | 62 | Bongo 1 body | provisional | 0.3288 | +0.0000 | 2322 → 1604 | 35 → 40 | 0.1923 | 0.0670 |
| hand-percussions-set-4 | 91 | Cha Cha Bell 1 | 62 | Cha Cha 1 body | provisional | 0.3008 | +0.0000 | 1043 → 2072 | 40 → 15 | 0.2081 | 0.0988 |
| hand-percussions-set-4 | 90 | Cha Cha Bell 1 | 60 | Cha Cha 1 mouth | provisional | 0.2900 | +0.0000 | 1223 → 1649 | 30 → 15 | 0.1299 | 0.0672 |
| hand-percussions-set-8 | 90 | Bongo Bell 2 | 60 | Bongo 2 mouth | provisional | 0.2778 | +0.0000 | 1225 → 1117 | 60 → 45 | 0.1653 | 0.0517 |
| hand-percussions-set-7 | 90 | Bongo Bell 1 | 60 | Bongo 1 mouth | provisional | 0.2518 | +0.0000 | 1178 → 1417 | 45 → 25 | 0.1047 | 0.0270 |
| hand-percussions-set-2 | 91 | Mambo Bell 2 | 62 | Mambo 2 body | provisional | 0.2505 | +0.0000 | 1287 → 1239 | 95 → 55 | 0.1925 | 0.0701 |
| hand-percussions-set-6 | 91 | Cha Cha Bell 3 | 62 | Cha Cha 3 body | provisional | 0.2440 | +0.0000 | 977 → 918 | 20 → 35 | 0.0547 | 0.0532 |
| hand-percussions-set-5 | 90 | Cha Cha Bell 2 | 60 | Cha Cha 2 mouth | provisional | 0.2416 | +0.0000 | 1093 → 1568 | 20 → 20 | 0.0523 | 0.0202 |
| hand-percussions-set-2 | 90 | Mambo Bell 2 | 60 | Mambo 2 mouth | provisional | 0.2415 | +0.0000 | 1196 → 1057 | 45 → 25 | 0.1266 | 0.0302 |
| hand-percussions-set-1 | 91 | Mambo Bell 1 | 62 | Mambo 1 body | provisional | 0.2289 | +0.0000 | 1851 → 1366 | 35 → 25 | 0.2119 | 0.0411 |
| hand-percussions-set-6 | 90 | Cha Cha Bell 3 | 60 | Cha Cha 3 mouth | provisional | 0.2034 | +0.0000 | 933 → 877 | 40 → 35 | 0.0404 | 0.0182 |
| hand-percussions-set-8 | 91 | Bongo Bell 2 | 62 | Bongo 2 body | provisional | 0.1905 | +0.0000 | 1296 → 880 | 95 → 95 | 0.1847 | 0.0402 |
| hand-percussions-set-1 | 90 | Mambo Bell 1 | 60 | Mambo 1 mouth | provisional | 0.1869 | +0.0000 | 734 → 739 | 55 → 25 | 0.0795 | 0.0298 |
| timbales-set-3 | 78 | Mambo bell | 60 | Mambo 3 mouth | provisional | 0.1637 | +0.0000 | 719 → 662 | 65 → 60 | 0.1321 | 0.0481 |

## Reproduce

Run `Pulso/tools/benchmark/run Foundry` from the workspace parent with uv and C++20 available. See `Pulso/docs/benchmark.md` in the neighboring Pulso checkout · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)
