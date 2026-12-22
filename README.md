<h1 align="center">Bytecat</h1>

<p align="center">
  <strong>A little cat that lives in your computer.</strong><br>
  A Windows 11 desktop companion that taps along as you type. PC stats are one click away.
</p>

<p align="center">
  <img src="docs/tiny-coworker.gif" width="468" alt="A ginger cat taps a keyboard, gives you a star after a high five, then wears the same star on a later day.">
  <br><sub>0.23.0 preview · Native animation with scripted gestures and a time cut</sub>
</p>

<p align="center">
  <a href="docs/Development.md#build-and-run"><strong>Build the 0.23.0 preview</strong></a> ·
  <a href="docs/Guide.md#desktop-companion">Quick start</a> ·
  <a href="docs/Animations.md">Animation gallery</a> ·
  <a href="#install-from-github">Published downloads</a>
</p>

> **Which version is this?** The full-body cat shown above is in the 0.23.0 source preview. The published 0.21.3 installers open with the monitor. The Store and GitHub update separately.

## A tiny coworker, no chores

Move your pointer and watch those eyes follow it. Start typing and a second pair of paws joins in. After a long stretch at the keyboard, pause for a moment. Your cat might bring coffee.

The first time you run Bytecat, a randomly generated cat appears. You might meet a shy tabby who takes a moment to wave or a playful cat who jumps twice. The same cat comes back after a restart. No feeding schedule, daily streak or account.

**Try a high five.** A shy cat hides behind its paws and peeks out. A playful one leaps into the air. See what your cat leaves for you. On another day, look between its ears. [See each cat’s three signature moves](docs/Guide.md#your-cats-three-signature-moves).

## A corner of your own

Keep just the cat on a transparent background, or right-click the tray cat and choose **Settings... → Window seat**. Pick a scene, adjust the opacity and let the light change with your local time. **Save Postcard...** makes a PNG of your cat, not a screenshot of your desktop.

<p align="center">
  <img src="docs/window-seat-backgrounds.png" width="640" alt="The same cat in Lamplight, Sunroom, Stillwater and City lights">
</p>

## Where did the charts go?

**Click the cat in the system tray** to see CPU, RAM, GPU, VRAM, disk and network activity. Click again to go back to your cat. Your chart preferences stay put. [Available readings](docs/Guide.md#readings) depend on your hardware and drivers.

<p align="center">
  <img src="docs/monitor-compact.png" width="298" alt="Graphite monitor with sample readings">
  <br><sub>Monitor view · Sample data</sub>
</p>

Right-click the tray cat for [Settings](docs/Guide.md#settings). In Monitor, use **Advanced → Metrics** to choose what to display. **Advanced → Companion → Preview Special Reaction** lets you try [all 18 reactions](docs/Guide.md#special-reactions) without waiting for the real trigger.

| Shortcut | Action |
| --- | --- |
| **Ctrl+Alt+W** | Show or hide Bytecat |
| **Ctrl+Alt+P** | Toggle click-through |

## Install from GitHub

[Get Bytecat free on the Microsoft Store](https://apps.microsoft.com/detail/9NVHF6MXDTFL), or choose the published **0.21.3** GitHub installer that matches **Settings → System → About → System type**.

| Windows 11 PC | Installer |
| --- | --- |
| Intel or AMD, 64-bit | [x64](https://github.com/vanzue/Bytecat/releases/download/v0.21.3/Bytecat-Setup-0.21.3-x64.exe) |
| Windows on Arm | [ARM64](https://github.com/vanzue/Bytecat/releases/download/v0.21.3/Bytecat-Setup-0.21.3-arm64.exe) |

The GitHub installers are unsigned. The ARM64 package was cross-compiled and checked for architecture and contents. Installation and runtime on ARM64 hardware remain unverified.

1. If Bytecat is running, right-click the tray cat and choose **Exit Bytecat**.
2. Run the installer and choose **Open Bytecat**. The widget appears in the top-right corner on first launch.
3. Right-click the tray cat to change settings. Check the hidden icons menu if you cannot see it.

The GitHub installer enables **Start with Windows** for the current user on a new installation. You can turn it off in the tray menu. Upgrades preserve your choice.

## Privacy

Bytecat runs locally without an account, ads, or telemetry. The desktop cat reacts to typing rhythm without reading what you type in other apps. The optional **Typed here** mode only displays text entered in its own Settings field. Bytecat checks media playback state without recording sound or requesting track titles. You can turn off these interactions in **Settings** (**Companion** in 0.21.3). [Read the privacy policy](docs/Privacy.md)

## Development

Bytecat uses C++20 and Win32. It draws directly into the layered window's pixel buffer by default, with an optional Direct2D backend.

[Changelog](CHANGELOG.md) · [Deployment handoff](DEPLOYMENT.md) · [Build and test](docs/Development.md) · [Acceptance checklist](tests/Acceptance.md) · [Project plan](PLAN.md) · [Release history](https://github.com/vanzue/Bytecat/releases) · [Support](https://github.com/vanzue/Bytecat/issues)
