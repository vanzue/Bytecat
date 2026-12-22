# Bytecat project plan

[Overview](README.md) · [Development guide](docs/Development.md) · [Acceptance checklist](tests/Acceptance.md)

## Product goal

Make Bytecat a small, familiar companion that reacts to your day and shows how your PC feels. Lead with a moment people can recognize (shared typing, coffee at a pause, a welcome after time away). Keep the monitor useful and legible without color. Stay quiet, local, lightweight, and out of the way.

## 0.23.0 · A cat first, data when wanted

The [native companion](docs/Guide.md#desktop-companion) starts as a small transparent cat. The tray icon expands or collapses the performance panel, preserving monitor configuration. Window Seat remains an optional scene. All three views use the same seeded identity and memory record. No onboarding window, character picker, account or external service.

[Companion design](docs/Companion-Design.md) · [Launch strategy and channel copy](docs/Launch.md) · [0.23.0 release notes](docs/Release-0.23.0.md) · [Test checklist](tests/Acceptance.md)

Check whether people recognize the same cat through behavior, discover the chart toggle, and find the cat unobtrusive during real work. This build is local; the published installer links still point to 0.21.3.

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
- **Appearance and settings.** The local preview now uses one on-demand Win32 Settings window and a smaller tray menu. Test the page at different display scales before considering additional controls.
- **Microsoft Store.** Verify the release MSIX with the actual Partner Center identity and test clean installation, upgrades, accessibility and startup behavior before submitting. Only promote the update on Store once it is available there.
- **Other desktop tools.** Defer a separate task list or standalone pet. First test whether one companion can move between a tiny view and a useful system monitor.
