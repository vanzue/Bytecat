# Bytecat user guide

[Back to Bytecat](../README.md) · [GitHub downloads](https://github.com/vanzue/Bytecat/releases/latest) · [Privacy](Privacy.md)

[Animation gallery](Animations.html) · [All previews and triggers](Animations.md). Open the HTML file locally in a browser to compare movements, pause or replay them without changing your cat.

## Desktop companion

The 0.23.0 development build opens directly to a small transparent cat. No setup or account is required. The first launch generates a random local seed. The cat's coat, eyes, nickname, temperament, preferred paw and little habits stay the same after restart. Hover over the tray icon to see its nickname.

- **Click the desktop cat** to high-five. The first touch leaves a small gift. It may also bring one when you return after ten minutes away. On another day look between its ears. A real coffee break, a music session and the anniversary of your first meeting can change small details.
- **Click the tray cat** to show performance data, then click again to collapse back to the cat. Choose **Advanced → Metrics** while expanded to control the rows. Collapsing leaves your preferences intact. Local counters still inform the cat's reactions when charts are not visible.
- **Right-click the tray cat** for the optional window seat, interaction controls, high-five and local postcard export. Select the window seat command again to return to Mini. You can use high-five even if clicks pass through the cat.
- The latest view is remembered. If you upgrade from 0.21.3 with **Sky Only** or **Off**, Bytecat stays in Monitor so companion interactions remain paused until you choose a cat view or enable the cat. Reset Window Settings returns to Mini without changing the cat or its memories. To move the same companion to another PC, exit Bytecat on both computers and copy `%LOCALAPPDATA%\Bytecat\companion.seed`, backing up the destination file first.

![Window Seat backgrounds at different times of day: Lamplight, Sunroom, Stillwater and City lights](window-seat-backgrounds.png)

### Your cat’s three signature moves

Right-click the tray cat → **Advanced → Companion → Preview [name]’s Moves (6 s)**. This plays your cat’s three moves in order without giving a gift, changing memories or switching cats. Check the temperament under the name in Settings.

| Temperament | After a high five | When typing pauses | In a quiet moment |
| --- | --- | --- | --- |
| Curious | **Paw Inspector** raises a magnifying glass. | **One Last Key** tests a key and recoils. | **Firefly Watch** tracks a little light. |
| Shy | **Peekaboo** hides behind both paws, then peeks out. | **Secret Smile** covers a bashful grin. | **Tail Blanket** curls up behind a fluffy tail. |
| Affectionate | **Blown Kiss** sends a heart floating up. | **Making Biscuits** kneads a little cushion. | **Cheek Rub** leans into a paw and purrs. |
| Playful | **Air Five** jumps up with both paws. | **Paper Plane** tosses a folded plane over the ears. | **Yarn Pounce** springs after a rolling ball. |

![Twelve moves, arranged by temperament and trigger. Preview illustrations, shown together for comparison.](personality-moves.gif)

With **Special reactions** on, try a high five from the tray or click the cat if click-through is off. The typing move needs **Tap while typing** and a short pause (3–5 seconds); shared reactions like Letter Block and Big Stretch take priority. The quiet move can appear while the cat is awake and undisturbed. Neither automatic move runs on every opportunity. Turn **Special reactions** off to keep the simple high five.

## Settings

Right-click the tray cat and choose **Settings...**. Pick **Cat**, **Window seat** or **Monitor** at the top. Changes apply and save immediately; close the window with **Esc** or the title-bar close button. Use **Tab** to move between controls, **Space** or **Enter** to activate them, and the left/right arrows to switch views while the view selector is focused.

**Background** sets the scene in Window seat, the Settings header and postcards. Click a thumbnail or focus one with Tab and use the left/right arrows. The preview updates immediately without switching your desktop view. Choose **Window seat** to see it on the desktop. The small Cat view stays transparent, and the Monitor theme is separate.

- **Lamplight** (default): a warm lamp, tea and two books on a walnut shelf.
- **Sunroom**: window light on linen, with a single olive branch in a clay vase.
- **Stillwater**: a quiet lakeshore, pines and a reflection that changes with the local light.
- **City lights**: the original pixel skyline.

**Regenerate cat** under the name creates a new companion with a different name and coat, fresh habits and its own memories. Your display and interaction settings stay the same. **Undo** restores the previous cat and its memories, even after restarting. Only one previous cat is kept; regenerating again asks before replacing it.

<img src="settings.png" alt="Bytecat Settings with view, size, position and interaction controls" width="360">

Drag **Opacity** to preview any value from 0% to 100%, or focus the slider and use the left and right arrows for 1% steps. Home and End select the endpoints. Each view saves its own value. In Cat and Window seat the whole scene fades. At 0%, reopen Settings from the tray to bring it back. In Monitor, **Panel opacity** changes only the background, leaving the readings visible. Window seat and the monitor panel fade to zero opacity at the edges. The center follows the slider. Postcards keep their full background.

Theme and compact layout appear only in Monitor. **Flying letters** needs **Tap while typing**; **Sing along with music** needs **Special reactions**. Disabling a parent option preserves the dependent preference. For multiple displays, screen margin, charts, metric visibility, reaction previews and recovery options, use **Advanced** in the tray menu.

## Position and appearance

Right-click the tray cat to open the menu. Mini and Window Seat share a click-through setting, off by default. The monitor defaults to click-through. Use **Settings → Position** and **Advanced → Display** to move between corners and monitors. If a display disconnects, Bytecat temporarily uses the primary display.

| Setting | Choices | Default |
| --- | --- | --- |
| Position | Any of the four corners | Top Right |
| Display | Primary display or a specific monitor | Follow Primary Display |
| Background | Lamplight, Sunroom, Stillwater, City lights | Lamplight |
| Theme | Terminal, Midnight, Ember, Graphite | Terminal |
| Layout | Standard or Compact | Standard |
| Layout → GPU Temperature | Show or hide the temperature under GPU | On when available |
| Widget Size | 62.5%, 75%, 87.5%, 100%, 125%, 150% | 75% |
| Screen Margin | 0, 8, 16, 24, 32 device-independent pixels (DIP) | 16 DIP |
| Opacity | 0–100% in 1% steps, saved per view | 100% for Cat and Window seat, 82% for the Monitor background |

**Standard** shows one minute of history for CPU, RAM, GPU, and VRAM. The system disk shows read and write speeds by default. **Compact** uses segmented bars for CPU and GPU, a continuous gauge for RAM, and tiles for VRAM. Turn individual charts back on from the same menu. Compact charts show the peak of each two-second interval.

With all five rows and disk rates, Standard measures 320 × 360 DIP at full widget size. Compact starts at 272 × 268 DIP and adds 20 DIP for each chart. At 150% Windows scaling and the default 75% widget size, Standard occupies 360 × 405 physical pixels. The default margin is 24 physical pixels because widget size does not affect the margin.

### Graphite

Choose **Settings → Theme → Graphite** for a charcoal background, white numbers, and gray charts. Orange highlights the prompt and download arrow. The sky shows the sun during the day and a silver moon at night. For a solid panel over busy windows, choose **Settings → Panel opacity → 100%**. This does not change the transparent mini cat.

![Graphite Compact in the 0.23.0 development build, with sample data](monitor-compact.png)

### Startup and recovery

- **Start with Windows** launches the installed app when you sign in to the current Windows account. Starting with 0.18.0, the GitHub installer enables this option by default. You can turn it off in Bytecat Settings. Future upgrades preserve the choice, and uninstalling removes the entry. If Windows has disabled the entry, check **Settings → Apps → Startup**.
- **Ctrl+Alt+W** shows or hides the widget. If hidden, click the tray cat once to reveal it. **Ctrl+Alt+P** toggles click-through. With click-through off, right-click the widget for its menu.
- If the visibility shortcut is unavailable, the tray menu says so. Launching Bytecat again reveals the widget. **Advanced → Move to Primary Display (Top Right)** restores a predictable position.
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

- Choose **Advanced → Metrics** in the tray menu to hide individual rows or the network footer. Toggle **RAM Amount** and **VRAM Amount** independently to show or hide each capacity label. **Metrics → Memory Display → Used** is the default for both. Select **Available** to see the remaining amounts. Capacities use GiB and TiB. Percentages and charts always show usage.
- **System Disk** follows the Windows volume. SSD identifies a device reporting no seek penalty. DSK is the generic label. Bytecat only shows disk temperature when the volume maps to one physical drive with a valid sensor. It checks about every 30 seconds while visible.
- Both layouts display full rate units such as KB/s and MB/s. Turn off **Disk Read / Write Rates** to use an activity chart in Standard or a bar in Compact. **Layout → Disk Chart** restores the compact history.
- Open **Current Readings** for a snapshot of internet connectivity, battery level, power source, energy saver, free disk space, and average disk transfer latency. Free space updates once per minute. Power changes use Windows notifications. Missing sources are omitted.
- **Busiest Logical Processor** and **Committed Memory** are opt-in under **Metrics**. The first adds the highest valid logical processor sample below CPU. The second shows committed memory as a share of the system commit limit in **Current Readings**. Missing readings can cause gaps.

## Pixel icons

Choose **Pixel Icons** and a metric to select **Running Cat**, **Liquid Gauge**, **Fan**, **Signal Bars**, **Pixel Matrix**, **Memory Stack**, **Drive Lights** (disk only), **Custom (.pixel)**, or **None**. In Monitor, the tray cat follows CPU activity. In Cat and Window seat it stays still so the fast runner timer can stop. **Preview All Icons (10 s)** animates the icons while the values and charts continue to show live samples.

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

In the monitor header choose **Cat and Sky**, **Cat Only**, **Sky Only**, or **Off**. **A Day with Bytecat (16 s)** previews expressions without changing settings.

![Eight everyday expressions](moods.png)

[Watch the full expression cycle](companion.gif)

- The cat greets you with heart eyes for two seconds at launch and four seconds after at least three minutes away.
- The higher of CPU and GPU usage drives the expression. Two consecutive samples at 15% or higher make the cat curious. Three at 40% bring focus. Three at 85% bring a sweat drop.
- Eight consecutive samples with RAM at 92% or VRAM at 96% also trigger the sweat drop. It indicates resource pressure and says nothing about temperature. After three samples below 25% load with memory pressure cleared, the cat can briefly smile.
- Under light load the cat gets sleepy after a minute of inactivity, or 15 seconds at night. It naps after three minutes.
- The sky follows local time. Dawn starts at 05:00, day at 08:00, sunset at 17:00, and night at 20:00. This works offline without location or weather data.

### Coat and flying letters (development builds)

The 0.23.0 companion keeps the same coat across themes, reactions and views. The published 0.21.3 installer does not include these changes.

**Settings → Flying letters** uses a single silver-blue monospaced style. Select **Off** for paws only, **Random bursts** for occasional characters (the first three seconds of a 30-second window), or **Random** for every merged typing pulse. Characters are drawn from letters, numbers and symbols, not the background input. Existing Occasionally and Always preferences map to Random bursts and Random.

**Typed here** shows the actual characters entered in the focused **Type here only** field inside Settings. The cat follows the short trail in the header and on the desktop. The field clears as it animates; moving focus elsewhere clears the trail. Typing in other apps can still move the paws, but Bytecat does not read or display that text. The separate Letter Block toy always uses its own C/A/T tiles.

## Input and media

![Examples of gaze directions and paw movements](interaction.png)

[Watch the mouse and typing preview](interaction.gif)

- **Follow pointer** checks the pointer every 75 ms and looks in one of eight directions. Its gaze centers about 0.6 seconds after you stop. A temporary horizontal turning point helps detect changes of direction.
- **Tap while typing** uses Windows keyboard activity notifications. Both key presses and releases may generate notifications. Bytecat merges events within 110 ms, so the animation follows the rhythm of your typing. It cannot tell you how many keys you pressed.
- **Sing along with music** checks [Windows media sessions](https://learn.microsoft.com/en-us/uwp/api/windows.media.control.globalsystemmediatransportcontrolssessionmanager) once a second. Music and video players that report playback through Windows can trigger it. The notes follow a preset rhythm. The animation is silent and never controls the player.

These options start enabled. Interactions work through click-through mode and pause when you hide the widget or select **Sky Only** or **Off**. Bytecat uses activity timing only outside its dedicated typing field. It does not save or upload input data, record audio or request track titles.

## Special reactions

Open **Advanced → Companion → Preview Special Reaction** to try any reaction. Turn off **Settings → Special reactions** to keep everyday expressions and your existing mouse and typing preferences. Manual previews remain available.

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
| Letter Block (development build) | At least four merged keyboard pulses within two seconds, then a short pause (3–5 seconds). A fast typing burst reserves Big Stretch instead. | Three minutes |

The cat looks up, tracks a toy block, then bats it away. The live toy cycles through C, A and T independently of what you type; manual previews always show C. Hardware reactions take priority. The released 0.21.3 installer does not include this scene.

With **Metrics → Network** enabled, check **Current Readings → Internet** for the latest [Windows connectivity hint](https://learn.microsoft.com/windows/win32/api/netioapi/nf-netioapi-getnetworkconnectivityhint). Bytecat checks it once per second and sends no internet probes. Windows can take time to detect a change. The first known state sets a baseline. Unknown readings interrupt the three-sample count. Local network transfers can continue while the internet is offline. The temperature threshold is an animation cue.

Fast Paws, Big Stretch and Letter Block require typing reactions. Seeing Stars requires mouse tracking. Active time pauses after one idle minute and resets after three idle minutes or when you hide the cat. Manual previews pause active time and do not consume a cooldown.

Each overflow reaction requires the reading to fall below 85% before it can trigger again. Missing samples do not reset the threshold. If both qualify together, the higher reading wins. These animations take priority over singing and leave memory usage and readings alone. Pausing all players ends the song at the next sample.
