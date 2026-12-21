# Execution profiles

Ctrl-click a piano key to open its execution profile. On the HTML keyboard, hold a key with a finger, or focus it and press Ctrl+Enter. The key no longer has a separate edit button. Right-click the 2D surface to audition its current strike; inside the editor this plays the draft without saving it.

The editor groups assignment, strike position, strike/contact and grip. The map and X/Y knobs share coordinates. Mallet angle, motion and grip do not move the strike point. Inner rings edit values; outer teal rings edit variation. Shift-drag selects the outer ring. Ctrl-scroll adjusts the value and Ctrl-Shift-scroll adjusts its variation.

Each assignment field has an Edit/Create toggle. Edit keeps the selected shared execution profile; Create makes a named copy for this key. Creating a keyboard layout copies its existing mappings into a separate layout. The affected-key list includes every layout that uses the shared profile. Save applies the draft; Cancel discards it. There are eight user profile slots and eight user layout slots; names support 1–24 printable ASCII characters. Full banks and duplicate names are reported before any data is written.

| Category | Controls | Meaning |
| --- | --- | --- |
| Assignment | Layout, profile, bell, Strike/Choke | Choke damps the selected bell without creating a new hit. |
| Position | Surface, X, Y, X/Y variation, ellipse/rectangle, area angle | Area angle rotates the variation region around the unchanged X/Y anchor. |
| Strike | MIDI/fixed velocity and variation, mallet angle and variation | MIDI mode uses incoming note velocity; its variation remains adjustable. Preview uses velocity 112. |
| Contact | Tip/shoulder/shaft, tangential speed, travel direction, follow-through | Independent physical inputs. Rebound and friction belong to the mallet. Named techniques and forced second-contact delay/strength are retired. |
| Grip | Starting grip and variation, Hand X, Hand Y, Hand area | Hand damping at impact, independent of strike position. |
| Release | On/off, opening duration and variation, delay, remaining fraction, curve | Off holds the starting grip. On opens after the delay toward the remaining fraction of starting grip. |

The grip graph uses the same linear, fast-opening and S-curve equations as playback. With zero starting grip or 100% remaining, the actual envelope is flat. A labeled dashed reference shows the selected curve's shape without suggesting a change in actual grip. A zero opening duration changes immediately at the end of the delay.

All profiles use one playback path. Velocity source and Mallet contact point are stepped knobs with text readouts in both editors. New data is appended after the released profile/layout records. Native kits use version 345; version 344 remains readable. See [canonical execution and migration](canonical-execution.md) for deliberate sound changes and import limits.

Validation includes the C++ execution-profile tests, the canvas interaction test, and `node scripts/test-execution-web.mjs <web-output>` for real Wasm audio, draft audition without state changes, parameter recall, instance isolation and MIDI timing.
