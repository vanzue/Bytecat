# Bytecat changelog

## 0.23.0 — Meet your tiny coworker · Release candidate

Changes since [0.21.3](https://github.com/vanzue/Bytecat/releases/tag/v0.21.3). **Not yet published.** [Deployment handoff](DEPLOYMENT.md) · [Draft release notes](docs/Release-0.23.0.md)

### Added

- A transparent desktop cat with a persistent name, coat, eyes, preferred paw, temperament, habit and keepsake. Twelve coat presets and four temperaments require no setup. **Regenerate cat** includes one step of undo, even after a restart.
- Three signature moves per temperament: after a high five, during a typing pause and in quiet moments. Preview your cat’s three moves from **Advanced → Companion** without changing its memories.
- Gifts that return on another day, reunions, shared coffee and music details, an anniversary scene and illustrated PNG postcards. No desktop capture or daily tasks.
- A Window seat with four time-responsive scenes: Lamplight, Sunroom, Stillwater and City lights.
- Letter Block, the 18th shared reaction. Its C/A/T tiles are independent of keyboard input.
- An offline [animation gallery](docs/Animations.md) with 82 previews, including variations, held poses, lighting and sample icons. The gallery and media tools are not part of the installed app.

### Changed

- New installations start in Cat view. Click the **desktop cat** for a high five and the **tray cat** to show or hide the monitor. The three views remember your last selection. The tray runner pauses outside Monitor.
- Native, modeless Settings replaces most tray controls. Adjust opacity independently from 0–100% for each view. Cat and Window seat share a click-through preference separate from Monitor.
- Refined the monitor’s typography, value alignment, spacing and header. Window seat and Monitor have softer edges. Background art is cached.
- Flying letters use a muted monospaced trail. Outside the focused **Typed here** pad, Bytecat reacts to keyboard timing without reading characters from other apps. The pad clears on focus loss or after the short animation.

### Upgrade and distribution

- Fixed legacy preference migration: users with **Sky Only** or **Off** and no saved view remain in Monitor, keeping companion input and media reactions paused. An explicit view choice in the new version takes precedence.
- The standalone installers target Windows 11 x64 and ARM64. The corresponding Microsoft Store package version is `1.23.0.0`. Interactive upgrades, sign-in behavior and removal still require deployment validation.

## 0.21.3 — 2026-12-15

Graphite, system disk monitoring, connectivity reactions and 17 shared reactions. [Published release and downloads](https://github.com/vanzue/Bytecat/releases/tag/v0.21.3).
