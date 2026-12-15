# Bytecat

A lightweight desktop monitor for Windows 11 with a pixel cat that reacts to system load, typing, and media playback.

[Download the latest release](https://github.com/vanzue/Bytecat/releases/latest) · [User guide](docs/Guide.md) · [Build from source](docs/Development.md)

![Bytecat in Terminal, Midnight, Ember, and Graphite, each shown in three layouts](docs/themes.png)

The rows show **Terminal**, **Midnight**, **Ember**, and **Graphite**. Each row shows the standard layout, the compact layout, and a compact layout with CPU and GPU charts enabled. The preview uses sample readings with the disk row hidden.

## Get started

1. Download the **x64** installer for an Intel or AMD PC, or **ARM64** for Windows on Arm. If you are upgrading, choose **Exit Bytecat** from the tray menu first.
2. Run the installer and select **Open Bytecat**. Look in the top-right corner of your primary display. The first samples appear after about a second.
3. Right-click the cat in the system tray to change the theme, size, display, or corner. Check the hidden icons menu if you do not see it.

**Start with Windows** is on by default for installed copies. Uncheck it in the tray menu to turn off automatic launch at sign-in.

| Action | Control |
| --- | --- |
| Show or hide the widget | Click the tray cat or press **Ctrl+Alt+W** |
| Toggle click-through | **Ctrl+Alt+P** |
| Keep the widget above other windows | **Always on Top** |
| Choose which charts to keep | **Layout → Compact**, then select individual charts |
| Try an animation | **Companion → Preview Special Reaction** |

## What the widget shows

Bytecat samples CPU, physical memory, system disk activity, and network transfer rates once a second. Choose **Metrics** to hide rows, switch memory amounts between **Used** and **Available**, or switch between disk rates and history. **Current Readings** shows a snapshot of internet connectivity, battery status, free space, and disk latency. It adds GPU activity, GPU temperature, and dedicated video memory when available. Charts cover the last minute. [How the readings work](docs/Guide.md#readings)

The cat runs as CPU usage rises, taps its paws while you type, and picks up a microphone when music or video starts. You can switch off each interaction from the tray. [Explore all 17 reactions](docs/Guide.md#special-reactions)

![A spray of droplets for RAM, bouncing pixels for VRAM, and a silent sing-along](docs/Overflow-Sing.gif)

## Privacy

Bytecat runs locally without an account or telemetry. It uses keyboard activity notifications without reading key contents. Media reactions check playback state without recording audio or reading track titles. [Input and media settings](docs/Guide.md#input-and-media)

## Development

The desktop app uses C++20 and Win32 with a native pixel renderer and optional Direct2D support. The installers package the native executable and pixel art for each architecture.

[Build and test](docs/Development.md) · [Acceptance checklist](tests/Acceptance.md) · [Project plan](PLAN.md) · [Release history](https://github.com/vanzue/Bytecat/releases)
