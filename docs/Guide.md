# Bytecat user guide

[Back to Bytecat](../README.md) · [GitHub downloads](https://github.com/vanzue/Bytecat/releases/latest) · [Privacy](Privacy.md)

## Position and appearance

Right-click the tray cat to open the menu. The widget starts above other windows with **Click Through** enabled, so you can keep working underneath it. Use **Position** and **Display** to move it between corners and monitors. If a selected display disconnects, Bytecat temporarily uses the primary display.

| Setting | Choices | Default |
| --- | --- | --- |
| Position | Any of the four corners | Top Right |
| Display | Primary display or a specific monitor | Follow Primary Display |
| Theme | Terminal, Midnight, Ember, Graphite | Terminal |
| Layout | Standard or Compact | Standard |
| Layout → GPU Temperature | Show or hide the temperature under GPU | On when available |
| Widget Size | 62.5%, 75%, 87.5%, 100%, 125%, 150% | 75% |
| Screen Margin | 0, 8, 16, 24, 32 device-independent pixels (DIP) | 16 DIP |
| Background Opacity | 65%, 82%, 92%, 100% | 82% |

**Standard** shows one minute of history for CPU, RAM, GPU, and VRAM. The system disk shows read and write speeds by default. **Compact** uses segmented bars for CPU and GPU, a continuous gauge for RAM, and tiles for VRAM. Turn individual charts back on from the same menu. Compact charts show the peak of each two-second interval.

With all five rows and disk rates, Standard measures 320 × 360 DIP at full widget size. Compact starts at 272 × 268 DIP and adds 20 DIP for each chart. At 150% Windows scaling and the default 75% widget size, Standard occupies 360 × 405 physical pixels. The default margin is 24 physical pixels because widget size does not affect the margin.

### Graphite

Choose **Theme → Graphite** for a charcoal background, white numbers, and gray charts. A single vivid orange highlights the cursor, the sun, and the cat's eyes. At night, the moon turns silver.

![Graphite in Standard by day and Compact at night, with sample readings](graphite.png)

### Startup and recovery

- **Start with Windows** launches the installed app when you sign in to the current Windows account. Starting with 0.18.0, the GitHub installer enables this option by default. You can turn it off from the tray. Future upgrades preserve the choice, and uninstalling removes the entry. If Windows has disabled the entry, check **Settings → Apps → Startup**.
- **Ctrl+Alt+W** or a single click on the tray cat shows or hides the widget. **Ctrl+Alt+P** toggles click-through. With click-through off, right-clicking the widget also opens the menu.
- If a shortcut is in use, the tray menu marks it unavailable. Launching Bytecat again reveals the existing widget. **Move to Primary Display (Top Right)** restores a predictable position.
- If both the tray icon and the visibility shortcut are unavailable, Bytecat keeps the widget visible. If the tray icon and the click-through shortcut are unavailable, the widget accepts right-clicks.
- Bytecat saves window settings and icon selections in `%LOCALAPPDATA%\Bytecat\sprites.ini`. **Reset Window Settings** restores the defaults, including Terminal and Standard, while preserving pixel icon choices and the sign-in setting.

## Readings

| Row | What the number means |
| --- | --- |
| CPU | Share of processor time spent busy between samples. Task Manager may use a different calculation. |
| RAM | Physical memory in use as a percentage of total physical memory. |
| GPU | Usage of the busiest engine across adapters. Bytecat groups Windows GPU Engine counters by adapter and physical engine, adds the process contributions, then takes the highest result. |
| GPU °C | The temperature of the discrete GPU selected for VRAM. On integrated-only systems Bytecat uses the first integrated GPU with a supported sensor. |
| VRAM | Dedicated memory in use on the discrete adapter with the most dedicated memory. Bytecat matches its DXCore adapter ID to the Windows GPU Adapter Memory counter. |
| SSD or DSK | Active time for the Windows volume. R and W show read and write rates. The two drive lights correspond to reads on the left and writes on the right. |
| ↓ and ↑ | Download and upload rates across active Ethernet and Wi-Fi interfaces. Units are decimal. Virtual interfaces can count the same traffic more than once. |

GPU activity and VRAM can refer to different adapters. A busy GPU can have plenty of free VRAM. Integrated-only systems omit the dedicated VRAM row. If GPU counters are unavailable, both graphics rows can disappear. A temporary gap shows `--` and leaves a break in the chart. After 15 consecutive misses, the affected row hides until readings return.

**Layout → GPU Temperature** controls the small reading under the GPU label. Bytecat checks the sensor about every three seconds while visible. If the driver provides no valid reading, the label stays centered. On hybrid laptops the busiest engine can be on a different GPU from the temperature sensor.

### Metrics and details

![Graphite with memory usage, GPU and SSD temperatures, and disk rates using sample data](system-disk.png)

- Choose **Metrics** in the tray menu to hide individual rows or the network footer. Toggle **RAM Amount** and **VRAM Amount** independently to show or hide each capacity label. **Metrics → Memory Display → Used** is the default for both. Select **Available** to see the remaining amounts. G and T stand for GiB and TiB. Percentages and charts always show usage.
- **System Disk** follows the Windows volume. SSD identifies a device reporting no seek penalty. DSK is the generic label. Bytecat only shows disk temperature when the volume maps to one physical drive with a valid sensor. It checks about every 30 seconds while visible.
- Compact rate suffixes K, M, and G stand for KB/s, MB/s, and GB/s. Turn off **Disk Read / Write Rates** to use an activity chart in Standard or a bar in Compact. **Layout → Disk Chart** restores the compact history.
- Open **Current Readings** for a snapshot of internet connectivity, battery level, power source, energy saver, free disk space, and average disk transfer latency. Free space updates once per minute. Power changes use Windows notifications. Missing sources are omitted.
- **Busiest Logical Processor** and **Committed Memory** are opt-in under **Metrics**. The first adds the highest valid logical processor sample below CPU. The second shows committed memory as a share of the system commit limit in **Current Readings**. Missing readings can cause gaps.

## Pixel icons

Choose **Pixel Icons** and a metric to select **Running Cat**, **Liquid Gauge**, **Fan**, **Signal Bars**, **Pixel Matrix**, **Memory Stack**, **Drive Lights** (disk only), **Custom (.pixel)**, or **None**. The tray cat always follows CPU activity. **Preview All Icons (10 s)** animates the icons while the values and charts continue to show live samples.

| Default icon | Behavior |
| --- | --- |
| CPU · Running Cat | Rests below 8%. At 8%, 20%, 45%, and 75% usage, the frame interval drops to 240, 160, 110, and 75 ms respectively. |
| RAM · Liquid Gauge | The water level follows memory usage. Waves and bubbles update every 225 ms or 150 ms under heavier load. |
| GPU · Fan | Stops at a displayed 0%. Runs at 0.5, 2.5, and 4 frames per second at 1%, 5%, and 10% usage. Reaches 20 frames per second at 75%. |
| VRAM · Memory Stack | Fills three layers from the bottom up in 24 steps. The chart shows 30 two-second peaks. The original 6 × 6 Pixel Matrix is still available. |
| SSD · Drive Lights | The left light shows reads and the right light shows writes. Transfers of at least 1 MB/s pulse once per second. |

### Make a custom icon

For the GitHub build, edit `CPU.pixel`, `RAM.pixel`, or `GPU.pixel` beside the executable, or create `VRAM.pixel` or `Disk.pixel`. Start with the [sample files](../assets). Use 16 rows of 16 characters each, saved as ASCII or UTF-8 without a byte order mark. Files inside a Microsoft Store package are read-only.

| Character | Pixel |
| --- | --- |
| `.` | Transparent |
| `#` | Metric accent color |
| `+` | Secondary theme color |
| `X` | Bright text color |
| `*` | Fills from the bottom as usage rises |

Reopen the tray menu and select **Custom (.pixel)** for that row. Missing or invalid artwork falls back to the default icon.

## Companion

Choose **Cat and Sky**, **Cat Only**, **Sky Only**, or **Off**. **A Day with Bytecat (16 s)** previews eight expressions for two seconds each and then restores your chosen mode.

![Eight everyday expressions](moods.png)

[Watch the full expression cycle](companion.gif)

- The cat greets you with heart eyes for two seconds at launch and four seconds after at least three minutes away.
- The higher of CPU and GPU usage drives the expression. Two consecutive samples at 15% or higher make the cat curious. Three at 40% bring focus. Three at 85% bring a sweat drop.
- Eight consecutive samples with RAM at 92% or VRAM at 96% also trigger the sweat drop. It indicates resource pressure and says nothing about temperature. After three samples below 25% load with memory pressure cleared, the cat can briefly smile.
- Under light load the cat gets sleepy after a minute of inactivity, or 15 seconds at night. It naps after three minutes.
- The sky follows local time. Dawn starts at 05:00, day at 08:00, sunset at 17:00, and night at 20:00. This works offline without location or weather data.

## Input and media

![Examples of gaze directions and paw movements](interaction.png)

[Watch the mouse and typing preview](interaction.gif)

- **Follow Mouse Movement** checks the pointer every 75 ms and looks in one of eight directions. Its gaze centers about 0.6 seconds after you stop. A temporary horizontal turning point helps detect changes of direction.
- **Tap Paws While Typing** uses Windows keyboard activity notifications. Both key presses and releases may generate notifications. Bytecat merges events within 110 ms, so the animation follows the rhythm of your typing. It cannot tell you how many keys you pressed.
- **Sing Along with Media** checks [Windows media sessions](https://learn.microsoft.com/en-us/uwp/api/windows.media.control.globalsystemmediatransportcontrolssessionmanager) once a second. Music and video players that report playback through Windows can trigger it. The notes follow a preset rhythm. The animation is silent and never controls the player.

These options start enabled. Interactions work through click-through mode and pause when you hide the widget or select **Sky Only** or **Off**. Bytecat keeps recent activity timing in memory. It does not save or upload input data, read key contents, record audio, or request track titles.

## Special reactions

Open **Companion → Preview Special Reaction** to try any reaction. Turn off **Play Special Reactions** to keep everyday expressions and your existing mouse and typing preferences. Manual previews remain available.

![Fast Paws, Big Stretch, Seeing Stars, Midnight Yawn, Coffee for You, and Welcome Back](Companion-Reactions.gif)

| Reaction | Trigger | Repeat interval |
| --- | --- | --- |
| Fast Paws | 12 merged keyboard events in two seconds | 20 seconds |
| Big Stretch | Eight seconds without typing after a burst | Two minutes |
| Seeing Stars | Four horizontal reversals in 1.5 seconds, at least 26 pixels per leg | 45 seconds |
| Midnight Yawn | 20 active minutes, between 23:00 and 05:00 local time | One hour |
| Coffee for You | A pause of at least three seconds after 50 active minutes | 90 minutes |
| Welcome Back | Return after ten minutes away | Once per return |
| RAM Overflow | RAM reaches 90%. The cat sprays droplets. | At least 30 seconds |
| VRAM Overflow | VRAM reaches 90%. The cat spits out bouncing pixels. | At least 30 seconds |
| Sing Along | A media session starts playing. The cat sings for about five seconds. | Every 30 seconds during continuous playback |
| Plugged In | The cat brings a cable when AC power returns. | 12 seconds |
| Unplugged | AC power disconnects. | 12 seconds |
| Low Battery | Below 15% while unplugged. Re-arms at 20% or on AC. | Five minutes |
| Lost Connection | Windows changes from online to offline, local only, or limited for three consecutive samples. | 30 seconds |
| Back Online | Windows reports internet access for three consecutive samples after a disconnect. | 30 seconds |
| Moving Blocks | Disk activity reaches 85% for five samples. Re-arms below 60%. | 90 seconds |
| Out of Space | Less than 5% free on the Windows volume. Re-arms at 8%. | Ten minutes |
| Cooling Off | GPU temperature stays at or above 82°C for five one-second samples. Re-arms below 75°C. | Two minutes |

With **Metrics → Network** enabled, check **Current Readings → Internet** for the latest [Windows connectivity hint](https://learn.microsoft.com/windows/win32/api/netioapi/nf-netioapi-getnetworkconnectivityhint). Bytecat checks it once per second and sends no internet probes. Windows can take time to detect a change. The first known state sets a baseline. Unknown readings interrupt the three-sample count. Local network transfers can continue while the internet is offline. The temperature threshold is an animation cue.

Fast Paws and Big Stretch require typing reactions. Seeing Stars requires mouse tracking. Active time pauses after one idle minute and resets after three idle minutes or when you hide the cat. Manual previews pause active time and do not consume a cooldown.

Each overflow reaction requires the reading to fall below 85% before it can trigger again. Missing samples do not reset the threshold. If both qualify together, the higher reading wins. These animations take priority over singing and leave memory usage and readings alone. Pausing all players ends the song at the next sample.
