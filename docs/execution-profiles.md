# Execution profiles

Ctrl-click a piano key to open its execution profile. On the HTML keyboard, hold a key with a finger, or focus it and press Ctrl+Enter. The key no longer has a separate edit button. Right-click the 2D surface to audition its current strike; inside the editor this plays the draft without saving it.

The editor groups assignment, strike position, strike/contact and grip. The map and X/Y knobs share coordinates. Mallet angle, motion and grip do not move the strike point. Inner rings edit values; outer teal rings edit variation. Shift-drag selects the outer ring. Ctrl-scroll adjusts the value and Ctrl-Shift-scroll adjusts its variation.

Each assignment field has an Edit/Create toggle. Edit keeps the selected shared execution profile; Create makes a named copy for this key. Creating a keyboard layout copies its existing mappings into a separate layout. The affected-key list includes every layout that uses the shared profile. Save applies the draft; Cancel discards it. There are eight user profile slots and eight user layout slots; names support 1–24 printable ASCII characters. Full banks and duplicate names are reported before any data is written.

| Category | Controls | Meaning |
| --- | --- | --- |
| Assignment | Layout, profile, bell, Strike/Choke | Choke damps the selected bell without creating a new hit. |
| Position | Surface, X, Y, X/Y variation, ellipse/rectangle, area angle | Area angle rotates the variation region around the unchanged X/Y anchor. |
| Strike | MIDI/fixed velocity and variation, mallet angle and variation | MIDI mode uses incoming note velocity; its variation remains adjustable. Preview uses velocity 112. |
| Contact | Tip/shoulder/shaft, tangential speed, travel direction, follow-through, withdrawal enable/delay/acceleration | Independent physical inputs. Rebound and friction belong to the mallet. Named techniques and forced second-contact delay/strength are retired. |
| Grip | Grip amount and variation, Hand X, Hand Y, Hand area | Target hand pressure and contact location, independent of strike position. |
| Closing | On/off, delay, duration, curve | Closes from current hand pressure to Grip amount; off applies the target immediately. |
| Release | On/off, opening duration and variation, delay, remaining fraction, curve | Off holds Grip amount. On opens after closing and its own delay toward the remaining fraction of Grip amount. |

The grip graph uses the same linear, fast and S-curve equations as playback. With zero Grip amount or 100% remaining, the opening stage is flat. A labeled dashed reference shows the selected release curve's shape without suggesting a change in actual grip. A zero opening duration changes immediately at the end of the release delay.

All profiles use one playback path. Velocity retains its From MIDI/Fixed source selector; Mallet contact point is a stepped knob with a text readout in both editors. New data is appended after the released profile/layout records. Native kits use version 345; version 344 remains readable. See [canonical execution and migration](canonical-execution.md) for deliberate sound changes and import limits.

Validation includes the C++ execution-profile tests, the canvas interaction test, and `node scripts/test-execution-web.mjs <web-output>` for real Wasm audio, draft audition without state changes, parameter recall, instance isolation and MIDI timing.


## Withdrawal and closing

The Strike grid flows left to right: Velocity (with the MIDI/Fixed dropdown),
Mallet contact point, Mallet angle, Tangential speed, Travel direction,
Follow-through, Withdraw after, Withdrawal acceleration. Withdraw mallet enables
an outward acceleration at the specified time after the first impact. Inward
momentum may still produce contact after withdrawal starts; no hit count or
second-hit timing/strength is synthesized. Existing eight-contact / 120 ms solver
bounds still apply. With withdrawal off, existing motion is unchanged.

Grip amount is the single target pressure for the bell-hand contact. Close hand
waits for Closing delay, then reaches that pressure over Closing time with the
Closing curve. It starts from the live hand pressure (zero on a silent, untouched
bell). Without closing it applies immediately. Release delay begins after closing
finishes; Grip release time, remaining fraction and Release curve then open the
same hand. Turning either stage off preserves its settings.

Choke applies this same envelope to the currently ringing voice without a new
impact. It cancels pending mallet contacts and excitation, preserves the ringing
modal state and acoustic source position, and keeps hand X/Y/area meaningful.
There is no fixed choke decay multiplier. Legacy choke assignments default to full grip, 18 ms closing and hold until the
new hand recipe is saved; previously their stored hand fields were ignored.
Switching Strike/Choke in a draft preserves settings: zero grip produces no hand
damping, so use a nonzero Grip amount for a choke.

Friction, hardness, mass, diameter, flex and restitution remain shared mallet
properties outside the execution profile. Copying an execution profile does not
copy a mallet. Newly stored motion/hand fields follow the released profile and
migration-marker blocks; all existing host parameter IDs are preserved.

## Position display and navigation

The teal surface-outline toggle switches between the normalized square and the
unfolded playable outer surface (including the flared lip). Both representations
use the same X/Y coordinates and variation. Dragging the shaped view inverts its
row width; switching the view never edits the profile. The bend is displayed as
an unfolded strip. This view follows the current Art shell's outer rings; it is
not an additional playable-area or hand-surface parameter.

The native and HTML profile previews use the live Art mesh. Drag or middle-drag
to orbit, Shift-drag to pan, Ctrl-drag or wheel to zoom; the HTML view also supports
pinch. Toolbar controls provide Orbit, Pan, zoom and reset. Right-click auditions
the draft. Camera/navigation do not write sound parameters or save the draft.

The native and HTML piano docks place variation controls to the left of the map and surface
selection / strike to the right. The bottom-left outline toggle uses the same
surface mapping as the profile editor. Search can target the current bell and its
microphones or all configured slots; shared controls remain available in either
scope. Teal superscripts identify slot numbers in results from multiple slots;
`B` identifies the secondary microphone of that slot.
