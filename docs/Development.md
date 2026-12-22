# Building Bytecat

[Project overview](../README.md) · [User guide](Guide.md) · [Acceptance checklist](../tests/Acceptance.md)

## Build and run

Use an x64 Windows 11 development machine with MSVC, Windows SDK 10.0.26100 or later, and the C++ build tools. The scripts locate the Visual Studio toolchain through `vswhere.exe`. The full IDE is optional. Install the MSVC ARM64 tools to cross-compile the Arm build.

From PowerShell in the repository root, run the following commands. Exit any running copy from the tray before launching the build. A second launch reveals the existing widget.

```powershell
.\Build.cmd Host
.\build\Bytecat-0.23.0.exe
```

Use `.\Build.cmd Host arm64` for `build\Bytecat-0.23.0-arm64.exe`. Launching a development build does not automatically register it for sign-in. It shares the current user's Bytecat settings with installed builds.

The first launch creates `%LOCALAPPDATA%\Bytecat\companion.seed`. Run `--companion` on the test executable to use an isolated temporary directory instead. Pass `--settings` to open the modeless Settings window, including when the widget is already running.

The default renderer draws opaque pixel spans directly into a premultiplied BGRA surface shared with the layered window. Pass `--auto` to use Direct2D and let it choose the rendering device.

## Source map

| Path | Responsibility |
| --- | --- |
| [host/Main.cpp](../host/Main.cpp) and [Layer.h](../host/Layer.h) | Win32 message loop, animation timing, Direct2D rendering, and per-pixel opacity |
| [Sampler.h](../host/Sampler.h), [Gpu.h](../host/Gpu.h), [Vram.h](../host/Vram.h) | System counters, network deltas, GPU engine usage, DXCore temperature, and dedicated memory |
| [Disk.h](../host/Disk.h), [Details.h](../host/Details.h) | Windows volume counters, asynchronous temperature queries, power notifications, and optional processor and commit readings |
| [Tray.h](../host/Tray.h), [Placement.h](../host/Placement.h), [Startup.h](../host/Startup.h) | Tray menu, shortcuts, display placement, preferences, and sign-in setting |
| [Settings.h](../host/Settings.h) | On-demand Win32 settings, using the existing placement commands and renderer |
| [Backdrop.h](../host/Backdrop.h) | Native 156 × 92 scene artwork shared by the widget, settings thumbnails and postcards. The renderer caches one active scene until the background or light phase changes. |
| [MonitorText.h](../host/MonitorText.h), [FlyingText.h](../host/FlyingText.h) | Cached Segoe UI grayscale glyphs, alpha composition and the monochrome flying text overlay |
| [Pixel.h](../host/Pixel.h), [Runner.h](../host/Runner.h), [Sprites.h](../host/Sprites.h) | Themes, bitmap lettering, animated icons, and custom pixel files |
| [Pet.h](../host/Pet.h), [WindowSeat.h](../host/WindowSeat.h), [Postcard.h](../host/Postcard.h) | Seeded identity and memories, full-body desktop rendering, on-demand PNG export |
| [CatCoat.h](../host/CatCoat.h) | Shared coat markings for ordinary faces and special reactions |
| [Companion.h](../host/Companion.h), [Interaction.h](../host/Interaction.h), [MediaPlayback.h](../host/MediaPlayback.h) | Moods, local time, input activity, and Windows media sessions |
| [Reactions.h](../host/Reactions.h) and [ReactionArt.h](../host/ReactionArt.h) | Trigger conditions, cooldowns, and the 46 × 17 companion canvas |
| [assets](../assets) and [packaging](../packaging) | Default pixel art, icon generation, MSI authoring, and installer UI |

## Native tests

```powershell
.\Build.cmd Host --test
```

This builds [tests/Native.cpp](../tests/Native.cpp), samples for six seconds, and exercises the widget, rendering, and settings. It writes an offscreen bitmap to `obj\native.bmp`. The test window may appear briefly. Add one option at a time, for example `.\Build.cmd Host --test --themes`.

| Option | Purpose |
| --- | --- |
| `--companion` | Verify the seeded cat, tray actions, memories and postcard. Exercise Settings view and preference changes, keyboard navigation, live synchronization, close and reopen. Captures `obj/settings-cat.png` and `obj/settings-monitor.png`. |
| `--minute` | Collect a full minute of readings. |
| `--themes` | Export theme, layout, boundary, and reaction frames under `obj\`. |
| `--d2d-themes` | Render the same fixed poses with the Direct2D software backend for comparison. Save the previous exports before running. |
| `--frames` | Save individual icon animation frames. |
| `--faces` | Export companion and input previews. |
| `--startup` | Test the sign-in toggle and path conflicts using a temporary registry key. The real startup entry stays untouched. |
| `--media` | Check play and pause detection with a temporary silent Windows media session. Pause other players first. |
| `--load` | Run a ten-second CPU stress test using all available hardware threads. |

Run interactive checks on a Windows desktop. A successful offscreen render cannot confirm tray registration, shortcut availability, or behavior after Explorer restarts. See the [acceptance checklist](../tests/Acceptance.md) for those steps.

## Package the app

Run these commands in sequence. Both architectures use the same intermediate directory. The installer build also uses the .NET Framework 4.x C# compiler to generate icons.

```powershell
.\Package.cmd
.\Package.cmd arm64
```

| Architecture | Output |
| --- | --- |
| x64 | `dist\Bytecat-Setup-0.23.0-x64.exe` |
| ARM64 | `dist\Bytecat-Setup-0.23.0-arm64.exe` |

The script builds the native host, packages the executable and default artwork into an MSI, and embeds it in the setup executable. It runs the x64 installer with `--verify`. Run the ARM64 installer with `--verify` on Windows on Arm and test installation there.

## Microsoft Store packaging

The Store candidate uses the two verified 0.23.0 application binaries and the three default pixel files. Store package version 1.23.0.0 maps to application version 0.23.0. Keep the verified installer files and executables together; if either changes, extract and compare both payloads again before updating the pins in `packaging/Store.ps1`. Never bypass the hash checks.

The packaging script checks SHA-256 against the verified release executables. Use the original binaries from each installer payload. Recompilation can produce a different hash. Preview builds go to `obj\Store-Preview` and use a local identity that cannot be submitted.

```powershell
.\packaging\Store.ps1 -Preview
```

For submission, use the exact values from **Partner Center → Product identity**. The following command uses PowerShell variables for those values.

```powershell
.\packaging\Store.ps1 -IdentityName $name -Publisher $publisher -PublisherDisplayName $publisherDisplayName -DisplayName $reservedName
```

The script validates both payloads and unbundles the result to verify that the two MSIX files are unchanged. Use the bundle under `dist\Store` with the matching Partner Center product. See the [English listing](StoreListing.md) and [privacy policy](Privacy.md). The listing requires a public policy URL.

### Launch media

Run from the repo root on Windows. Neither command rebuilds the release binaries, reads the user's cat profile or captures a real desktop. The exporter renders the native widget in a hidden window with fixture seed 598, scripted reactions, a time cut and sample counters. It uses the MSVC x64 tools and the .NET Framework C# compiler. Motion output additionally needs FFmpeg with libx264 on PATH.

```powershell
.\packaging\Promo.cmd           # Four 1920 × 1080 Store images
.\packaging\Promo.cmd --motion  # Also refresh the README GIF and vertical MP4
```

Use the exact filenames listed in [Store copy](StoreListing.md). Older files under `dist/StoreListing` may still exist. Review the [launch plan](Launch.md) before publishing. The generated recording inputs under `obj/Launch` are disposable.

### Animation gallery

Open [Animations.html](Animations.html) locally. The player is one self-contained file with no server, network requests or access to Bytecat settings. [Animations.md](Animations.md) lists every preview and links to individual clips. These files are documentation only, not part of the app or installer.

To regenerate, use the same MSVC setup as the launch media, plus Python 3 with Pillow 9.1+ for the offline packing step. The optional reel uses Segoe UI and FFmpeg with libx264.

```powershell
.\packaging\Gallery.cmd           # docs/Animations.html and docs/Animations.md
.\packaging\Gallery.cmd --reel    # Also dist/Bytecat-Animations.mp4
```

Edit the catalogue in `packaging/Gallery.cpp` and the player in `packaging/Gallery.html`, not the generated files. Native frames use fixed seed fixtures, example gestures, clock phases and synthetic monitor values. The packer removes duplicate frames without changing the playback timing. It marks held poses and keeps the old 46 × 17 art on a separate track. The intermediate BGRA and TSV files in `obj` can be discarded after generation.

### Final checks

Before certification, verify packaged startup and the **Start with Windows** tray control on a test account. The standalone executable manages a Run key while the Store package declares a Windows startup task. Check that disabling startup persists across updates. Test the packaged app separately from the standalone copy.

## Prototypes and historical measurements

- [Companion design](Companion-Design.md) explains the seeded desktop behavior and optional monitor.

- [Companion Studio](Companion-Studio.html) is an offline interactive sketch of the first six reactions. Open the local HTML file in a browser. Live mode uses shorter timings.
- [Bytecat 0.12 performance report](Performance-0.12.html) contains a three-minute recording from an earlier build. Open it locally to inspect individual samples. Use fresh measurements when evaluating the current version.
- [Preview.cs](../preview/Preview.cs) is the original Windows Forms and GDI+ layout experiment. It supports dragging, pinning, and exiting with Escape. The native installers exclude this program.

To build the legacy preview, run `.\Build.cmd Preview`. Use `.\Build.cmd Preview --test` for a 60-second offscreen run that writes `build\test.txt` and `build\preview.png`.
