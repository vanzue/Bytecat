# Bytecat project plan

[Overview](README.md) · [Development guide](docs/Development.md) · [Acceptance checklist](tests/Acceptance.md)

## Product goal

Keep CPU, memory, graphics, and network activity readable at a glance while the user works in another app. The widget should stay quiet, use little memory, and leave keyboard focus alone. Labels, shapes, and position should communicate the readings even without color.

## Current release

Bytecat ships as a native Windows 11 desktop widget with x64 and ARM64 installers. It supports one minute of history, four themes, compact and standard layouts, display and corner selection, click-through, and sign-in startup. The pixel companion reacts to system load, local time, input activity, and media playback.

The original 320 × 204 DIP prototype explored a draggable two-column layout. The current app stacks the metrics vertically and uses tray controls for placement. The [user guide](docs/Guide.md) describes the current dimensions and controls.

### Architecture

- A single C++20 process owns the Win32 window, tray icon, timers, and reusable pixel surface. Direct2D remains available through `--auto`. System sampling runs once per second. Animation timing follows the active icons and companion state.
- The widget reads CPU time, physical memory, system disk activity, and network interface counters through Windows APIs. GPU and VRAM readings depend on available counters. Missing data leaves gaps in history.
- The tray menu writes local preferences to `sprites.ini`. The installer manages the current user's sign-in entry. Bytecat runs without a user account service or telemetry.

## Validation priorities

1. Test installation, updates, removal, and sign-in behavior on clean Windows 11 x64 and ARM64 systems. Include an upgrade after the user turns off automatic startup.
2. Measure steady-state CPU and memory use, startup latency, and resource growth over 24 hours. Compare idle, typing, and animation-heavy sessions. Keep hardware and power settings consistent.
3. Exercise integrated and discrete GPUs, multiple adapters, missing counters, multiple CPU groups, network changes, sleep, and resume. Compare against the corresponding Windows counters.
4. Check monitor changes, DPI scaling, Explorer restarts, keyboard navigation, screen readers, and high contrast. Test Win+D and virtual desktops separately from always-on-top behavior.

## Options under consideration

These are design candidates. They carry no release date.

- **Presentation and power.** Evaluate full-screen hiding, lock-screen suspension, and a desktop-pinned mode. Compare the current layered window with D3D11, DXGI, and DirectComposition for transparency, power use, text clarity, and recovery after device loss.
- **Appearance and settings.** Explore a light theme and system theme matching. If the tray menu becomes too crowded, consider an on-demand C# and WinUI 3 settings app. The original design proposed versioned JSON, atomic writes by the host, and a same-user named pipe with bounded messages and version checks.
- **Microsoft Store.** Evaluate MSIX packaging, accessibility, clean upgrades, store artwork, publisher identity, and pricing before submission.
- **Other desktop tools.** A local task list could use SQLite, custom drawing, and native text input. A standalone companion could use WIC sprites and on-demand animation. Keep the monitor independent until another tool has a clear need for shared infrastructure.
