# Native release checklist

[Build and test instructions](../docs/Development.md) · [User guide](../docs/Guide.md)

Use this checklist for each candidate build. Record the Bytecat version, architecture, Windows build, CPU, graphics adapters, display scaling, and power mode. Record any skipped checks and the reason. The legacy layout preview has a separate test.

## Companion 0.23.0

- [ ] Run `.\Build.cmd Host --test --companion`. Confirm the isolated seed, preferences, memories and PNG tests pass.
- [ ] On first launch expect one transparent cat and no setup window. Click for the first gift, relaunch and check its appearance and keepsake. Repeated touches should show a familiar habit with some variation.
- [ ] Expand stats from the tray, change visible rows, minimize back to Mini and expand again. Confirm that data settings persist and the same cat appears. Check independent click-through in the two layouts.
- [ ] Reset window settings. Verify the same companion returns to Mini and previewing a reaction does not consume a memory.
- [ ] Use **Advanced → Companion → Preview [name]’s Moves** in Cat, Window seat and Monitor. Compare all three moves with the [guide](../docs/Guide.md#your-cats-three-signature-moves). Check the temporarily shown portrait returns to Sky Only or Off where applicable. Confirm the seed, gifts, settings and shuffled ending are unchanged.
- [ ] Try an actual high five, a short typing pause and an undisturbed minute. Check that new input interrupts automatic moves, higher-priority reactions win, and hiding, switching cats or turning off Special reactions stops the moves. With reactions off, high fives should still work.

## Settings

- [ ] With an isolated seed, use Regenerate cat. Verify a new name and coat in Settings, the tray and the widget. Reopen, cancel a second regeneration, then Undo. The previous memories and seed should return exactly; the display preferences should not change.
- [ ] Open Settings twice, including via `--settings`. Confirm a single native window appears. Tab through its controls and change views with the arrow keys. Escape closes Settings, not the widget.
- [ ] Switch all four backgrounds by mouse and keyboard. Check the selected thumbnail, header, desktop Window seat and postcard match. Confirm the Cat view remains transparent and the Monitor theme, opacity, seed and memories do not change. Check after restart and at each local time transition.
- [ ] Check all selectors, confirm changes are live and reopen to verify persistence. Only Monitor shows theme and compact layout. Check Ctrl+Alt+P and tray-icon changes while Settings is visible.
- [ ] Move the window between displays with different scaling. Confirm no clipping and no change to the cat or its seed. Check that an unavailable startup option does not alter a different installation.

## Installation and startup

- [ ] Test a clean install under a standard Windows 11 account on x64 and on Arm hardware. Check the Start menu shortcut, tray icon, and installed version.
- [ ] Upgrade from the previous release. Verify that layout, theme, monitor, icon choices, and companion preferences survive. With **Sky Only** or **Off** in 0.21.3, confirm the upgrade opens in Monitor without companion input or media activity. Explicitly switch to Cat or Window seat, then restart and check the chosen view is remembered.
- [ ] Verify that **Start with Windows** defaults to on for a new installation. Sign out and back in. Confirm that exactly one widget appears.
- [ ] Turn startup off. Reset window settings, upgrade, and sign in again. Verify that Bytecat stays closed. Re-enable startup and repeat.
- [ ] Uninstall and check that the shortcut and sign-in entry are gone. Test the Store package separately if one becomes available.

## Tray and window

- [ ] A tray click switches between the cat and monitor once. When hidden it restores the current view. Check that the menu can hide or exit and Settings can change topmost state.
- [ ] Press **Ctrl+Alt+W** from another app. Check the unavailable message and recovery path if the shortcut is taken. Launching Bytecat again should reveal the existing widget.
- [ ] In Monitor press **Ctrl+Alt+P** to disable click-through. Open the context menu, then restore click-through and confirm that clicks reach the underlying app.
- [ ] Restart Explorer and check that the tray icon returns. Exit normally and verify that the icon disappears and both shortcuts are released.
- [ ] Drag opacity across its full range. Check live feedback, 1% arrow steps, Home and End. Set different percentages for each view and restart. A 0% cat must be recoverable from the tray. Verify that monitor text and charts stay opaque.
- [ ] Check all corners, margins, widget sizes, themes, and layouts. Restart and verify saved choices. Unplug and reconnect a selected monitor.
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
- [ ] Preview all icons, eight expressions, and 18 special reactions. Readings and charts should continue to use real samples during previews.
- [ ] Check that coat, eye colors and characteristic gestures survive a theme switch, preview and restart.
- [ ] Verify Off, Random bursts, Random and Typed here. Test case, punctuation and IME commits in the focused pad. Confirm that changing focus clears letters, the desktop never echoes other apps, and turning off typing hides the pad.
- [ ] Check Window seat and Monitor over light and dark desktops. The edges should fade to zero without a colored fringe. Cat, foreground text and saved postcards should not pick up the vignette.
- [ ] Try Letter Block from the tray and after a short typing pause. Check that the eyes track the tile, a paw bats it away, and disabling typing prevents automatic appearances. The toy cycles through decorative C/A/T letters regardless of input.
- [ ] Check that RAM and VRAM alerts trigger at 90%, respect their cooldowns, and rearm only below 85%. Test simultaneous alerts and missing readings with simulated samples.
- [ ] Check mouse, typing, and media toggles independently. Pause all media sessions and verify that singing stops. Hide the widget and check that interaction pauses.

## Resource use

- [ ] Warm up for 60 seconds. Sample once a second for ten minutes per scenario. Measure the visible widget and the hidden widget separately. Include an empty-window baseline and post-settings measurements if those builds are available.
- [ ] Report the median and 95th percentile for private working set, private bytes, dedicated and shared GPU memory, and CPU normalized to total machine capacity. The initial single-widget targets are a private working set below 12 MB and mean CPU below 0.3%. Report actual results alongside the targets.
- [ ] Measure time to first frame over ten launches, separating cold and warm starts.
- [ ] Run for 24 hours and check for growth in memory, handles, and graphics resources.
