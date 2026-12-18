<h1 align="center">Bytecat</h1>

<p align="center">
  <strong>A desktop cat that knows how your PC feels.</strong><br>
  A live system monitor for Windows 11, with a pixel cat that taps along as you type.
</p>

<p align="center">
  <a href="https://apps.microsoft.com/detail/9NVHF6MXDTFL"><strong>Get Bytecat free on Microsoft Store</strong></a> ·
  <a href="#install-from-github">GitHub installers</a> ·
  <a href="docs/Guide.md">User guide</a>
</p>

<p align="center">
  <img src="docs/bytecat-live.gif" width="298" alt="Bytecat in Graphite Compact mode with live CPU, RAM, GPU, disk and network readings and a pixel cat previewing special reactions">
  <br><sub>Recorded on Windows 11 · Live readings with reaction previews</sub>
</p>

## Meet your desktop cat

The little runner speeds up as your CPU gets busy. The cat above the charts follows your pointer, sings silently when music plays, and might even bring you coffee after a long stretch of work.

Right-click the tray cat and choose **Companion → Preview Special Reaction** to try [all 17 reactions](docs/Guide.md#special-reactions) without filling up your RAM.

## Keep an eye on your PC

Watch CPU, RAM, GPU, VRAM, disk activity, and network speeds in a corner of your desktop. **Standard** shows a minute of history. **Compact** lets you keep just the charts you want. [Available readings](docs/Guide.md#readings) depend on your hardware and drivers.

<p align="center">
  <a href="docs/themes.png"><img src="docs/bytecat-themes.png" width="680" alt="Compact widgets in Terminal, Midnight, Ember and Graphite, from left to right"></a>
  <br><sub>Terminal · Midnight · Ember · Graphite — <a href="docs/themes.png">See all layouts with sample data</a></sub>
</p>

The widget lets clicks pass through by default. Right-click the cat in the system tray to change the theme, monitor, corner, or visible metrics.

| Shortcut | Action |
| --- | --- |
| **Ctrl+Alt+W** | Show or hide Bytecat |
| **Ctrl+Alt+P** | Toggle click-through |

## Install from GitHub

For Bytecat 0.21.3, choose the installer that matches **Settings → System → About → System type**.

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

Bytecat runs locally without an account, ads, or telemetry. It responds to keyboard activity without reading what you type. It checks media playback state without recording sound or requesting track titles. You can turn off these interactions under **Companion**. [Read the privacy policy](docs/Privacy.md)

## Development

Bytecat uses C++20 and Win32. It draws directly into the layered window's pixel buffer by default, with an optional Direct2D backend.

[Build and test](docs/Development.md) · [Acceptance checklist](tests/Acceptance.md) · [Project plan](PLAN.md) · [Release history](https://github.com/vanzue/Bytecat/releases) · [Support](https://github.com/vanzue/Bytecat/issues)
