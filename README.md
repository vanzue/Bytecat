# Bytecat

Bytecat is a Windows 11 desktop widget that shows CPU, memory, graphics, disk, and network activity beside a pixel cat. It stays in a corner, lets clicks pass through, and can be hidden with **Ctrl+Alt+W**.

[GitHub releases](https://github.com/vanzue/Bytecat/releases/latest) · [User guide](docs/Guide.md) · [Privacy](docs/Privacy.md) · [Support](https://github.com/vanzue/Bytecat/issues) · [Build instructions](docs/Development.md)

![Graphite with RAM and VRAM usage, GPU and SSD temperatures, disk transfer rates, and network traffic](docs/system-disk.png)

*Graphite with sample data. The available sensors depend on your hardware and drivers.*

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

## Make it yours

| Action | Control |
| --- | --- |
| Show or hide the widget | Click the tray cat or press **Ctrl+Alt+W** |
| Toggle click-through | **Ctrl+Alt+P** |
| Move the widget | **Display**, **Position**, and **Screen Margin** |
| Hide individual rows | **Metrics** |
| Switch RAM and VRAM amounts | **Metrics → Memory Display → Used** or **Available** |
| Pick charts for a smaller widget | **Layout → Compact**, then choose individual charts |
| Check internet, power, disk space, and latency | **Current Readings** |
| Preview any of the 17 special reactions | **Companion → Preview Special Reaction** |

![Terminal, Midnight, Ember, and Graphite in three layouts](docs/themes.png)

*From top to bottom, Terminal, Midnight, Ember, and Graphite. Each theme appears in Standard, Compact, and Compact with selected charts. These examples hide the disk row.*

## Read the numbers

**RAM** and **VRAM** show used capacity and utilization by default. Choosing **Available** changes the capacity label only. The charts and percentages always show usage.

**GPU** shows the busiest graphics engine across adapters. **VRAM** tracks dedicated memory on the discrete adapter with the most memory. GPU and disk temperatures appear when Windows provides valid readings. [Hardware and sensor details](docs/Guide.md#readings)

**SSD** or **DSK** shows the activity of the Windows volume. **R** and **W** show read and write speeds. The footer shows network transfers. Local transfers can continue when Windows reports no internet access.

## The companion

The cat runs as CPU usage rises, follows pointer movement, taps its paws while you type, and sings silently during media playback. It also reacts to changes in power and connectivity. [All reactions and triggers](docs/Guide.md#special-reactions)

![RAM overflow, VRAM overflow, and the silent sing-along](docs/Overflow-Sing.gif)

## Privacy

Bytecat runs locally without an account, ads, or telemetry. It responds to keyboard activity without reading what you type. It checks media playback state without recording sound or requesting track titles. You can turn off these interactions under **Companion**. [Read the privacy policy](docs/Privacy.md)

## Development

Bytecat uses C++20 and Win32. It draws directly into the layered window's pixel buffer by default, with an optional Direct2D backend.

[Build and test](docs/Development.md) · [Acceptance checklist](tests/Acceptance.md) · [Project plan](PLAN.md) · [Release history](https://github.com/vanzue/Bytecat/releases)
