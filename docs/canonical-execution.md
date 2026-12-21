# Canonical execution model — Foundry 4.0

Foundry has one physical owner for each quantity. The VST, native-canvas web editor and HTML editor use the same engine and parameter IDs. This is an intentional sound-model change: keep a copy of 3.6 kits/projects when comparing or rolling back. Other Pulso instruments retain Common's prior behavior until they opt into `Options::instrumentOwned`.

## Ownership and disposition

| Owner | Keep | Retire or combine |
| --- | --- | --- |
| Bell | Calibrated factory/measured modes, tuning, intrinsic decay, material, dimensions, thickness, stiffness, wear, defects, nonlinearity | Shared Wall/Wear/Temperature overlays no longer modify these properties a second time. |
| Mallet (per bell) | Hardness, mass, diameter, contact location, wear, shaft flex, friction, restitution | Shared Mass/Elasticity/Diameter/Angle/Touch time/Rebound overlays retire. Contact time is derived. Mallet preset writes hardness explicitly; editing hardness replaces that default. |
| Execution position | Surface, X/Y, ellipse/rectangle, X/Y variation, area angle | Classic position and automatic Gesture offsets retire. The main map is a separate **Audition surface**, never an implicit edit to a shared key profile. |
| Execution strike | MIDI/fixed velocity, variation, mallet angle, tip/shoulder/shaft, tangential speed, travel direction, follow-through | Gesture, Contact technique, Edge proximity, Glancing amount, Double chance/sensitivity/delay/strength retire as sound-generation switches. |
| Execution hand | Starting grip, variation, Hand X/Y/area, release enable/delay/duration/variation/remaining/curve | Main Grip knob, Finger release, old Hand position and release-shaped handheld mount damping retire. Mount support still has its own static loss. |
| Auxiliary pad | Identified bell, X/Y and pressure | A separate contact, not another unnamed copy of execution grip. |
| Player | Common hand choice/alternation, L/R strength/scatter/touch, humanization/style; Foundry momentum, accents, fatigue, timing scale | Foundry's second alternation/drift/memory/personality pass retires. An authored sequence offset remains distinct from timing variation. |
| Microphone | A/B placement, capsule/pattern, level, polarity, alignment | Bleed knob retires. Other bells reach each microphone through geometric propagation paths. |
| Bell mix | Bell level, pan, stereo width, mute | Output + Trim combine into Bell level. Mic levels and Master remain separate stages. |
| Studio | One synthetic or imported room, Room level; explicitly separate Reverb FX and Echo FX | Legacy environment delay/tail and duplicate imported IR level retire. |
| Processing | EQ, compression, drive, limiter, FX transient attack/sustain | These are processing stages, not aliases for shell decay or grip. |

`Source/Canonical.hpp` is the shared retired-ID inventory. Both UI renderers filter it. `Source/ExecutionProfile.hpp` supplies profile labels, units, ranges, choices, variation pairs and categories to the HTML bridge. Physical quantities remain independently editable even when several of them influence the same audible characteristic.

## Event resolution

1. Resolve the selected shared profile or the explicit audition draft, plus that bell's physical mallet/shell settings. A choke is a separate action and creates no impact.
2. Select incoming MIDI velocity or the fixed profile velocity.
3. Apply live channel position offsets for routed MIDI. Main-map/draft audition already supplies absolute coordinates and does not apply the offsets a second time.
4. Advance the shared player once for the authored strike. Resolve hand power, scatter, orientation and timing; then momentum, accents and fatigue.
5. Sample bounded variation once. Rotate the ellipse/rectangle around X/Y; reject out-of-surface samples with a bounded 64-attempt fallback. Stored coordinates and profiles are never overwritten by sampled values.
6. Latch the physical contact and grip envelope, excite the bell, and process subsequent contacts without advancing the player again. MIDI, piano, sequencer, map and draft audition enter this pipeline.

Live grip CC takes over the currently sounding hand envelope with a 5 ms ramp and holds that value until the next strike. It does not rewrite Starting grip or a shared profile. Historical CC/host IDs remain reserved; CC1's live-hand action is retained without restoring the old main Grip knob.

## Contact and capture approximations

Tangential speed is cm/s; travel direction is degrees in the surface plane; follow-through is acceleration toward the surface in m/s². The local-plane contact solver bounds restitution to 0.85, uses Coulomb friction and ballistic return time, and emits at most eight contacts within 120 ms. With no restitution or no return acceleration there is no incidental second hit. A contact leaving the playable area terminates the chain. This is a bounded physical approximation, not a deformable-body simulation. Author a deliberate second stroke as a separate performance event.

Each microphone gets its detailed local radiation plus one effective propagation path from every other active bell. Cross paths combine contact/body radiation into frequency-dependent gains and an effective flight delay. Histories are interleaved and shared per source; coefficients settle when geometry is stationary. Removing/readding a bell clears its history validity. Allocation happens during construction, not in the audio callback.

Synthetic and imported rooms are mutually exclusive. Selecting an imported room with no loaded WAV produces no room contribution; it does not silently fall back to a synthetic room. Explicit Reverb FX and Echo FX remain available on either choice.

The main stage uses actual contact meters for impact positions. The profile preview shows the stored anchor, angle and variation region; it does not fabricate a forced second-contact animation.

## State and compatibility

Published host IDs and the original 26 profile fields, eight name words and layout records retain their offsets. Six new profile fields and per-bell gain-import bookkeeping are appended after the old layout bank. Kit format 345 writes them; 344 and older supported kit formats remain readable. Old profile values use the existing zero-as-unset encoding. Save commits a complete canonical recipe; Cancel and draft audition do not change the saved profile.

| Legacy data | Import behavior / limit |
| --- | --- |
| Profile name, layout, key/bell bindings, X/Y and grip/release settings | Retain original offsets and values. |
| Glancing profile technique | Missing tangential speed defaults to twice old Glide speed in cm/s. Saving stores the explicit value. |
| Double-contact profile technique | Missing follow-through defaults to 80 m/s². Mallet restitution still determines whether a bounce occurs; old delay/strength are not replayed as a copied impulse. |
| Output + Trim | On activation or kit import, apply the difference from the last imported Trim to Bell level. Audio callbacks do not migrate partially restored gain state; kits are normalized before live writes. Persist the imported value in appended state so repeated writes and save/recall cannot compound the gain. The retired Trim automation lane has no live gain stage. Values beyond Bell level's released −48…+6 dB range clamp; review extreme legacy gain stacks. |
| Legacy environment | Map to one synthetic-room type, send level and early reflections. Old room distance/width/pan have no exact counterpart. |
| Mallet preset and custom hardness restored together | Explicit hardness wins regardless of write order. Changing only the preset writes its hardness default. |
| Shared material/contact overlays; old gesture offsets, forced double sensitivity, artificial bleed and duplicate player macros | Reserved values can be read for reference/rollback but no longer add a second DSP layer. There is no exact general conversion of contradictory global/per-bell settings. Revisit these presets with the canonical controls. |
| Legacy main Grip saved as a static knob | Does not override an execution profile after recall. Transfer the intended pressure/release to that profile's Grip controls. Live controller takeover remains supported. |

Legacy named technique fields are import hints only. Changing them on an already canonical, saved profile cannot activate an alternate engine. Back up original state before saving migrated kits: retired state values alone do not recreate the old algorithms.

## Validation and release gates

Run `scripts/test.sh`, Common `make test`, `node scripts/test-profile-model.cjs`, native VST3 build, the Wasm build and `scripts/test-execution-web.mjs`. `Source/tests/capture-budget.cpp` exercises 4/13 bells with both physical microphones at 48/96 kHz; it reports host timing instead of imposing a flaky machine-dependent CI threshold. Native/Wasm audio comparison uses Common's `tools/web/compare.py`.

See the PR's validation record for measurements. Actual Android Chrome audio, final portrait/landscape visual review and full platform DAW builds are release gates. The execution host's timing is not an Android guarantee. Merge Common first, then pin Foundry to that exact reviewed revision; publish the VST and both web views from the same Foundry commit only after these gates pass.
