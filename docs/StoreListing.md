# Bytecat · Microsoft Store listing draft for 0.23.0

English (United States). Use only with the companion-first update, not the 0.21.3 listing. The text from **Product name** through **Description** is customer-facing.

## Product name

Bytecat

## Short description

A pixel cat that taps along as you type. Your Windows 11 PC stats are one click away.

## Description

You sit down to work. A little cat puts its paws on a tiny keyboard and starts typing with you.

Click your cat for a high five. It might leave a star, a yarn ball, a fish or a clover. On another day, look between its ears.

Every cat has a name, a coat and a few habits of its own. Some take a moment to say hello. Others jump up twice. The same cat comes back when you restart your PC. There’s no feeding schedule, no streak to keep up and no penalty for taking time away.

Keep just the cat in a corner, or give it a window seat with warm lamplight, a sunlit room, a quiet lake or city lights. The light changes with your local time. Save a postcard of your cat without capturing your desktop.

Want to check your PC? Click the cat in the system tray to see CPU, memory, graphics, disk and network activity. Click again to tuck the charts away. Available readings depend on your hardware and drivers.

Right-click the tray cat for Settings. Change the size, position, opacity or interactions. Turn on click-through to work underneath the cat. Press Ctrl+Alt+W to hide or show Bytecat.

Bytecat runs locally without an account, ads or app telemetry. The desktop cat uses typing rhythm, not text from other apps. The optional Typed here effect only displays characters you enter in Bytecat’s own Settings field. Music reactions use playback status, not recordings or song titles.

## Suggested category and search terms

Utilities & tools · desktop pet, pixel cat, desktop companion, desktop widget, virtual pet, system monitor, PC stats

[Privacy policy](https://github.com/vanzue/Bytecat/blob/main/docs/Privacy.md) · [Support](https://github.com/vanzue/Bytecat/issues)

## Screenshot order

Generate with `packaging\Promo.cmd`. Use the four named files, not any theme-only exports left from an earlier release. These are enlarged native renders on presentation backgrounds using a sample cat, scripted poses and sample readings.

| File in `dist/StoreListing/` | Caption |
| --- | --- |
| `01-Typing.png` | A tiny coworker taps along with you. |
| `02-High-Five.png` | A playful high five leaves a little star. Other cats bring different gifts. |
| `03-Window-Seat.png` | The same star returns on another day, here in Lamplight. Time compressed. |
| `04-Monitor.png` | Click the tray cat to check performance or hide the charts. Sample readings. |

## Certification notes

Bytecat uses `runFullTrust` for its native Win32 layered widget, settings, tray icon, shortcuts and local counters. `globalMediaControl` checks playback state only. No playback commands, microphone access or track metadata are used.

Exit any standalone copy first. On a clean launch, look in the top-right corner for a transparent pixel cat. **Click the desktop cat** for a high five. **Click the tray cat** to expand or collapse the monitor. The cat is clickable by default; the monitor defaults to click-through. If needed, check the tray overflow area. Right-click the tray cat → **Settings...** for all three views and interaction controls. Use **Advanced → Companion → Preview Special Reaction** to try a reaction without waiting. **Exit Bytecat** quits the app. No sign-in or test credentials required.
