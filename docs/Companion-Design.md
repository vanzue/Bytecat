# Bytecat · A cat first, a monitor when wanted

[Desktop controls](Guide.md#desktop-companion) · [Native tests](Development.md) · [Project plan](../PLAN.md)

> Your cat is there when you turn on your PC. Click the cat for a high five, or click the tray icon to see how your PC is doing.

## One small companion

Launch directly into a transparent pixel cat. No forms, character selection, setup dialog or account. Keep the animal recognizable when the user visits the window seat, opens charts, restarts Windows or resets window settings.

| Action | Result |
| --- | --- |
| Click the desktop cat | High-five, with a signature response and a small variation |
| Click its tray icon | Show stats or collapse back to the small cat; reveal the widget if hidden |
| Right-click | Settings, window seat, high-five, postcard and advanced options |
| Minimize the monitor | Return to the small cat without clearing visible rows |
| Ctrl+Alt+W / Ctrl+Alt+P | Hide or reveal Bytecat / toggle click-through |

Only the monitor offers chart, layout and metric controls. Keep its click-through preference independent of the cat. Local readings still inform expressions, coffee, power and resource reactions. The smaller views do not run fast chart animation timers.

## Quiet backgrounds

Keep the center clear for the face, gestures and flying letters. Use light and large shapes rather than adding more props. The selected backdrop is independent of the cat seed and monitor theme. Lamplight is the default; the original city remains available. The four small previews use the same artwork as the full window seat. [Compare the scenes](window-seat-backgrounds.png).

## One seed, familiar habits

`host/Pet.h` creates one local random seed on first use. Version 1 uses a fixed order of draws from `std::mt19937` so the same seed reproduces the same appearance on ARM64 and x64. Preserve that mapping, including trait tables and draw order. Add new versions explicitly rather than rerolling existing cats. Test a known fixture and check the distribution across many seeds.

An explicit **Regenerate cat** action is the only in-app way to change the seed. The next cat must have a different coat and nickname. Keep one previous seed and its memory fields in the same atomic update; do not switch cats if the write fails. Refresh the desktop, Settings and tray together. **Undo** restores the prior record and removes the extra copy.

The seed determines a nickname, one of twelve natural coats, eye colors, markings, temperament, preferred paw, favorite gesture and keepsake. Pure white differs from cream. Tabby stripes extend to the cheeks and tail. Only some white cats have different-colored eyes.

### Same cue, different response

Each temperament has [three exclusive moves](Guide.md#your-cats-three-signature-moves), separate from the 18 shared reactions. For example, after a high five a shy cat hides behind both paws, while a playful cat jumps high enough to show its hind feet. Design for a recognizable silhouette at desktop size. The preferred paw leads where appropriate.

`host/Personality.h` computes poses on the existing pixel grid. A move lasts 24 steps of 75 ms. After a high five the move fits between contact and the original shuffled ending. A typing pause can trigger one in the 3–5 second window if no shared reaction or stretch takes precedence. The first quiet opportunity comes after 30–46 seconds. After a move starts, wait at least 30 seconds for another typing move and 45–75 seconds for a quiet one. Manual high fives remain available. Reuse the one-second sample and the short-lived touch timer; never schedule a permanent animation loop.

The preview plays all three moves for the current cat, separated by 300 ms of rest. It never consumes a shuffled ending or writes the profile. No additional seed draws, timestamps on disk or input data are needed.

The main response is consistent. For every five ordinary touches the in-memory shuffle contains two full favorite gestures, a subtle version, one different habit and a quiet ending. Avoid adjacent identical endings. Use the existing one-second clock for quiet movement and breathing. Typing, pointer activity, sleep and resource reactions take precedence.

## Memory without upkeep

A first high-five or a genuine return after time away leaves one small object. On another day the same gift turns up between the cat's ears. A later coffee scene can bring a second mug. A music session leaves a small detail on the window seat. The anniversary is derived from the first meeting date. No daily obligations, penalties, streaks or activity history.

`companion.seed` is stored next to `sprites.ini`, independently of display settings. The background widget only uses keyboard timing, not the characters typed. Flying letters use random characters or a brief preview of text entered directly in the focused Settings pad. Previewing never earns a memory. Exporting a postcard renders the cat, not a screenshot of the user's desktop.

## Promotion and validation

Open with a recognizable moment: a tiny coworker typing, coffee when the user pauses, or a welcome after time away. Then zoom out to the actual desktop and demonstrate the one-click stats toggle. Label time cuts and reaction previews. Keep public release claims separate from development footage.

Watch whether people recognize their companion by its habits, find the stats toggle, and leave it visible voluntarily. Ask what made them hide it. Preserve local-only operation: use opt-in feedback, not app telemetry. Measure steady-state resource use with the monitor open, collapsed and hidden on the same device.
