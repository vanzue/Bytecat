# Bytecat 0.23.0 · Deployment handoff

**Task for the next agent:** validate a clean install and an interactive **0.21.3 → 0.23.0** upgrade on Windows 11 x64 and ARM64. Return a pass/fail report with evidence. **Do not publish, tag, submit to the Store or replace the owner's installed app without separate approval.** The latest public GitHub release at handoff is [v0.21.3](https://github.com/vanzue/Bytecat/releases/tag/v0.21.3).

[Changelog](CHANGELOG.md) · [Full acceptance checklist](tests/Acceptance.md) · [Build instructions](docs/Development.md) · [Draft release notes](docs/Release-0.23.0.md) · [Store copy](docs/StoreListing.md)

## 1. Identify the candidate

The private handoff ZIP contains the source snapshot, `REVISION.txt` (Git commit), two unsigned installers in `dist/Bytecat-0.23.0-RC/`, their `SHA256SUMS.txt`, the original Store inputs under `build/` and launch media. Extract to a new folder and work from its root. **Git does not carry the build outputs.** If you only have a clone, request the ZIP to validate this exact candidate. Do not substitute a previous 0.23.0 build or an old loose MSI.

| Windows target | Setup file | SHA-256 (setup, not installed EXE) |
| --- | --- | --- |
| Intel/AMD x64 | `Bytecat-Setup-0.23.0-x64.exe` | `f82591a7ac8d61ee54b6214030666b63791c9ba877125f335dbe34acca426d39` |
| Windows on Arm | `Bytecat-Setup-0.23.0-arm64.exe` | `5df0f8d0b343959fef7e7881c186a6c0a148b55c2498e6f94f790ad1b11b3941` |

Run on a matching test machine in PowerShell. Check the printed digest against this table from the pushed commit as well as the file supplied with the installer. `--verify` checks the embedded MSI without installing it.

```powershell
$ErrorActionPreference = 'Stop'
$arch = [Runtime.InteropServices.RuntimeInformation]::OSArchitecture.ToString().ToLowerInvariant()
if ($arch -notin 'arm64','x64') { throw "Unsupported OS architecture: $arch" }
$rc = Resolve-Path 'dist/Bytecat-0.23.0-RC'
$name = "Bytecat-Setup-0.23.0-$arch.exe"
$setup = Join-Path $rc $name
$digest = (Get-FileHash -Algorithm SHA256 -LiteralPath $setup).Hash
$digest
if ([IO.File]::ReadAllLines((Join-Path $rc 'SHA256SUMS.txt')) -notcontains "$digest  $name") { throw 'Wrong installer' }
$p = Start-Process -FilePath $setup -ArgumentList '--verify' -Wait -PassThru
if ($p.ExitCode -ne 0) { throw "Verification failed: $($p.ExitCode)" }
```

## 2. Protect the existing installation

- Prefer separate standard-user accounts or restorable VM snapshots. Test each architecture separately. Do not run the Store and standalone versions together; a second launch can reveal the first process instead of starting the new build.
- The development machine is **not a clean upgrade baseline**. Its ARM64 MSI registration was still 0.21.3 while a manually copied executable already reported 0.23.0. An extra development shortcut may exist. Neither a matching file version nor a running widget proves that the installer worked.
- Before any authorized in-place test, exit via **Exit Bytecat**. Record the install path, registered version, shortcut target and sign-in choice. Back up `%LOCALAPPDATA%\Bytecat\companion.seed` (including Undo), `sprites.ini` and any customized `.pixel` files beside the executable. Keep these private. Never regenerate the owner's cat to test a feature.
- The launcher skips a same-version installation. If 0.23.0 was already installed, restore a clean snapshot or a real 0.21.3 baseline. Do not overwrite the EXE or edit MSI registration to simulate an upgrade. If changed builds have already reached testers, agree on a new version before distributing replacements.

## 3. Run the matrix

On **each architecture**, run the following in independent snapshots. Launch the verified setup with no arguments, accept the normal Windows prompts and choose **Close** at the end before launching from Start. Do not use a silent install for this test.

```powershell
$p = Start-Process -FilePath $setup -Wait -PassThru
"Setup exit: $($p.ExitCode)"  # 0 = success; 3010 = reboot required; 1602 = cancelled
```

| Case | Expected evidence |
| --- | --- |
| Clean standard account | One per-user entry, one Start shortcut, new transparent cat, startup on by default. |
| Upgrade with sign-in enabled | Install the published 0.21.3 of the same architecture first. Set a distinctive theme and metrics, exit, then update. Confirm both settings and startup survive. |
| Upgrade with sign-in disabled | Disable startup in 0.21.3. Test **Sky Only** and **Off** with no `PetView`. After updating, Monitor stays selected and companion interaction stays paused. Choosing Cat explicitly should work and persist. |
| Restart and sign-in | Verify the installed path and version, one process when enabled, none when disabled, and both hotkeys with no competing copy. The cat, preferences and local memories survive restart. |
| Removal | Use Windows **Installed apps**. Check the shortcut, registration and startup entry are removed. Record whether user data remains; do not delete it. |

Expected executable under `%LOCALAPPDATA%\Programs`: `Bytecat\Bytecat.exe` (x64) or `Bytecat ARM64\Bytecat.exe` (ARM64). Verify Windows Installer registration and compare the installed file to the exact host supplied in the handoff:

```powershell
$arm = $arch -eq 'arm64'
$folder = if ($arm) { 'Bytecat ARM64' } else { 'Bytecat' }
$product = if ($arm) { '{7DF62087-4889-4809-AA63-48077259225D}' } else { '{564CBC2F-E31D-4057-A02E-5741DFC1938C}' }
$hostFile = if ($arm) { 'build/Bytecat-0.23.0-arm64.exe' } else { 'build/Bytecat-0.23.0.exe' }
$installed = Join-Path $env:LOCALAPPDATA "Programs\$folder\Bytecat.exe"
$msi = New-Object -ComObject WindowsInstaller.Installer
if ($msi.ProductInfo($product,'VersionString') -ne '0.23.0') { throw 'MSI version mismatch' }
if ((Get-FileHash $installed).Hash -ne (Get-FileHash $hostFile).Hash) { throw 'Installed EXE mismatch' }
Get-Process Bytecat -ErrorAction SilentlyContinue | Select-Object Id,Path
```

Smoke-test the desktop high five, tray stats toggle, Window seat, independent opacity and click-through, reaction previews, postcard export and persistence. `Ctrl+Alt+W` toggles visibility; `Ctrl+Alt+P` toggles click-through. If opacity is zero, right-click the tray icon → **Settings...** or launch the installed EXE with `--settings`. Test Regenerate/Undo only on disposable profiles.

## 4. Failure handling and rollback

An earlier **silent** upgrade attempt to **0.22.0** returned MSI `1603` with `SECREPAIR: Hash mismatch`, `MSI_LUA: Elevation prompt disabled for silent installs` and `SECUREREPAIR: SecureRepair Failed` (`3202B708`). This is historical evidence, not a result for the current interactive candidate.

On failure, stop. Record the time, setup exit code, previous and resulting MSI versions, file hashes and relevant **Event Viewer → Windows Logs → Application → MsiInstaller** events. Request a verbose installer log on a disposable machine if needed. Redact account names and paths before sharing. Do not disable Windows Installer protections, clear its cache or treat a file copy as a fix. Roll back with the VM snapshot. For an authorized real installation, confirm the recovery plan with the owner before uninstalling or restoring the previous signed-in configuration and user files.

## 5. What has already passed

- Fresh staged-source builds of both hosts and installers. Both setup `--verify` runs passed. The embedded MSI/CAB files were extracted and their executable and three artwork files matched the build inputs by SHA-256.
- Native ARM64 and emulated x64 tests on Windows 11 on Arm: legacy opt-out migration, startup setting logic, 512 identities, 576 signature frames, 3,200 reaction frames, 2,592 layouts, Settings, persistence, PNG and restart. The x64 Direct2D theme suite also passed. Global shortcut registration was occupied by a running instance; verify it on a clean account.
- Local MSIX bundle `1.23.0.0` packed, unpacked and verified for both targets. This is **not** a Store submission. Physical x64 installation, interactive upgrades, sign-in, removal and long-duration stability remain open.

## 6. Separate release gates

Use a separate checkout if rebuilding: `Package.cmd` and `Package.cmd arm64` share intermediates and must run sequentially. Rebuilding can change hashes. Never bypass the pinned host checks in `packaging/Store.ps1`. Use the handoff's `build/` and `assets/` with `./packaging/Store.ps1 -Preview` for local Store validation only. Never upload a `LocalPreview-NOT-FOR-SUBMISSION` bundle. Real Store packaging requires the exact Partner Center identity and separate approval.

Return a row per test: **OS/build · CPU architecture · starting version · sign-in before/after · setup SHA-256 · exit code · registered version · installed hash match · result · evidence**. List skipped tests and blockers. Only after sign-off should the release owner consider tagging and publishing the two installers and checksums. Keep the handoff ZIP private. Update public download links only after their target builds are available.
