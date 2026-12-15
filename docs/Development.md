# Building Bytecat

[Project overview](../README.md) · [User guide](Guide.md) · [Acceptance checklist](../tests/Acceptance.md)

## Build and run

Use an x64 Windows 11 development machine with MSVC, Windows SDK 10.0.26100 or later, and the C++ build tools. The scripts locate the Visual Studio toolchain through `vswhere.exe`. The full IDE is optional. Install the MSVC ARM64 tools to cross-compile the Arm build.

From PowerShell in the repository root, run the following commands. Exit any running copy from the tray before launching the build. A second launch reveals the existing widget.

```powershell
.\Build.cmd Host
.\build\Bytecat-0.21.3.exe
```

Use `.\Build.cmd Host arm64` for `build\Bytecat-0.21.3-arm64.exe`. Launching a development build does not automatically register it for sign-in. It shares the current user's Bytecat settings with installed builds.

The default renderer draws opaque pixel spans directly into a premultiplied BGRA surface shared with the layered window. Pass `--auto` to use Direct2D and let it choose the rendering device.

## Source map

| Path | Responsibility |
| --- | --- |
| [host/Main.cpp](../host/Main.cpp) and [Layer.h](../host/Layer.h) | Win32 message loop, animation timing, Direct2D rendering, and per-pixel opacity |
| [Sampler.h](../host/Sampler.h), [Gpu.h](../host/Gpu.h), [Vram.h](../host/Vram.h) | System counters, network deltas, GPU engine usage, DXCore temperature, and dedicated memory |
| [Disk.h](../host/Disk.h), [Details.h](../host/Details.h) | Windows volume counters, asynchronous temperature queries, power notifications, and optional processor and commit readings |
| [Tray.h](../host/Tray.h), [Placement.h](../host/Placement.h), [Startup.h](../host/Startup.h) | Tray menu, shortcuts, display placement, preferences, and sign-in setting |
| [Pixel.h](../host/Pixel.h), [Runner.h](../host/Runner.h), [Sprites.h](../host/Sprites.h) | Themes, bitmap lettering, animated icons, and custom pixel files |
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
| x64 | `dist\Bytecat-Setup-0.21.3-x64.exe` |
| ARM64 | `dist\Bytecat-Setup-0.21.3-arm64.exe` |

The script builds the native host, packages the executable and default artwork into an MSI, and embeds it in the setup executable. It runs the x64 installer with `--verify`. Run the ARM64 installer with `--verify` on Windows on Arm and test installation there.

## Microsoft Store packaging

The Store package uses the two original 0.21.3 application binaries and the three default pixel files. The GitHub EXE installers remain independent. Store package version 1.21.3.0 maps to application version 0.21.3.

The packaging script checks SHA-256 against the verified release executables. Use the original binaries from each installer payload. Recompilation can produce a different hash. Preview builds go to `obj\Store-Preview` and use a local identity that cannot be submitted.

```powershell
.\packaging\Store.ps1 -Preview
```

For submission, use the exact values from **Partner Center → Product identity**. The following command uses PowerShell variables for those values.

```powershell
.\packaging\Store.ps1 -IdentityName $name -Publisher $publisher -PublisherDisplayName $publisherDisplayName -DisplayName $reservedName
```

The script validates both payloads and unbundles the result to verify that the two MSIX files are unchanged. Use the bundle under `dist\Store` with the matching Partner Center product. See the [English listing](StoreListing.md) and [privacy policy](Privacy.md). The listing requires a public policy URL.

To export listing screenshots, run the theme tests at 150% display scaling and render the resulting sample frames.

```powershell
.\Build.cmd Host --test --themes
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /optimize+ /out:obj\StoreScreens.exe packaging\StoreScreens.cs
.\obj\StoreScreens.exe
```

Before certification, verify packaged startup and the **Start with Windows** tray control on a test account. The standalone executable manages a Run key while the Store package declares a Windows startup task. Check that disabling startup persists across updates. Test the packaged app separately from the standalone copy.

## Prototypes and historical measurements

- [Companion Studio](Companion-Studio.html) is an offline interactive sketch of the first six reactions. Open the local HTML file in a browser. Live mode uses shorter timings.
- [Bytecat 0.12 performance report](Performance-0.12.html) contains a three-minute recording from an earlier build. Open it locally to inspect individual samples. Use fresh measurements when evaluating the current version.
- [Preview.cs](../preview/Preview.cs) is the original Windows Forms and GDI+ layout experiment. It supports dragging, pinning, and exiting with Escape. The native installers exclude this program.

To build the legacy preview, run `.\Build.cmd Preview`. Use `.\Build.cmd Preview --test` for a 60-second offscreen run that writes `build\test.txt` and `build\preview.png`.
