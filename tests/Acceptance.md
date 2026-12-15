# Native release checklist

[Build and test instructions](../docs/Development.md) · [User guide](../docs/Guide.md)

Use this checklist for each candidate build. Record the Bytecat version, architecture, Windows build, CPU, graphics adapters, display scaling, and power mode. Record any skipped checks and the reason. The legacy layout preview has a separate test.

## Installation and startup

- [ ] Test a clean install under a standard Windows 11 account on x64 and on Arm hardware. Check the Start menu shortcut, tray icon, and installed version.
- [ ] Upgrade from the previous release. Verify that layout, theme, monitor, icon choices, and companion preferences survive.
- [ ] Verify that **Start with Windows** defaults to on for a new installation. Sign out and back in. Confirm that exactly one widget appears.
- [ ] Turn startup off. Reset window settings, upgrade, and sign in again. Verify that Bytecat stays closed. Re-enable startup and repeat.
- [ ] Uninstall and check that the shortcut and sign-in entry are gone. Test the Store package separately if one becomes available.

## Tray and window

- [ ] Find the cat in the system tray or the hidden icons menu. Each click should toggle visibility exactly once. With the widget hidden, check that the menu can show it, change its topmost state, and exit.
- [ ] Press **Ctrl+Alt+W** from another app. Check the unavailable message and recovery path if the shortcut is taken. Launching Bytecat again should reveal the existing widget.
- [ ] Press **Ctrl+Alt+P**. Confirm that the default click-through mode lets the app underneath receive clicks and keep focus. Turn click-through off and open the widget's context menu.
- [ ] Restart Explorer and check that the tray icon returns. Exit normally and verify that the icon disappears and both shortcuts are released.
- [ ] Check all corners, margins, widget sizes, opacity levels, themes, and layouts. Restart and verify saved choices. Unplug and reconnect a selected monitor.
- [ ] Test 100%, 150%, and 200% display scaling. Check small text, three-digit readings, chart continuity, and aligned units. Include keyboard navigation, screen readers, and high contrast.
- [ ] Record behavior with Win+D and virtual desktop changes. Always-on-top and desktop pinning are separate behaviors.

Native tests send window messages directly. A log entry of `tray added=0` means the run could not verify integration with the Windows tray.

## Readings and reactions

- [ ] Compare idle, short workload, and sustained transfer readings with Windows counters. Check that network changes, disconnection, lock, sleep, and resume do not create false spikes.
- [ ] Test integrated-only graphics, multiple GPUs, and missing or recovering counters. Confirm that missing samples display gaps and unavailable rows can hide and return.
- [ ] Check disk rates and latency against the Windows volume. Test a secondary boot disk, unavailable temperature, a spanned volume, and missing disk counters. Verify row switches survive a restart.
- [ ] With a virtual adapter still up, simulate loss of internet access and recovery. Check **Current Readings → Internet**, three-sample confirmation, transient unknown readings, and uninterrupted service through a second adapter.
- [ ] Verify AC changes, transient and sustained link changes, and simulated low battery, space pressure, sustained disk activity, and GPU heat. Check re-arm thresholds and previews.
- [ ] Check that RAM and VRAM amounts default to used on upgrade. Switch **Metrics → Memory Display** to **Available**, restart, and verify that only the amounts change. Check that the row visibility settings survive the switch.
- [ ] Check GPU temperature against the driver reading for the VRAM adapter. Toggle **Layout → GPU Temperature**, restart, and verify the preference. Check that missing temperatures leave a centered GPU label and the same row height.
- [ ] Preview all icons, eight expressions, and 17 special reactions. Readings and charts should continue to use real samples during previews.
- [ ] Check that RAM and VRAM alerts trigger at 90%, respect their cooldowns, and rearm only below 85%. Test simultaneous alerts and missing readings with simulated samples.
- [ ] Check mouse, typing, and media toggles independently. Pause all media sessions and verify that singing stops. Hide the widget and check that interaction pauses.

## Resource use

- [ ] Warm up for 60 seconds. Sample once a second for ten minutes per scenario. Measure the visible widget and the hidden widget separately. Include an empty-window baseline and post-settings measurements if those builds are available.
- [ ] Report the median and 95th percentile for private working set, private bytes, dedicated and shared GPU memory, and CPU normalized to total machine capacity. The initial single-widget targets are a private working set below 12 MB and mean CPU below 0.3%. Report actual results alongside the targets.
- [ ] Measure time to first frame over ten launches, separating cold and warm starts.
- [ ] Run for 24 hours and check for growth in memory, handles, and graphics resources.
