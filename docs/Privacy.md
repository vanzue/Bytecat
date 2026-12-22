# Bytecat privacy policy

Effective December 15, 2026 · Windows desktop app

Bytecat works on your device. It does not require an account, display ads, include analytics, or transmit your readings or interactions to the developer or third parties.

## What the widget uses

- **System readings.** Bytecat asks Windows for CPU, memory, graphics, disk, temperature, battery, and network information. It uses transfer counters and the Windows connectivity status. It does not inspect network traffic contents or contact an external server to test your connection. Charts keep up to one minute of readings in memory.
- **Keyboard and mouse.** The desktop widget uses keyboard timing, recent pointer positions and time since the last input. It never opens global key payloads or reads what you type in other apps. Random letters are independent of the keys pressed. If you select **Typed here**, only the dedicated field in Bytecat Settings displays your characters. It clears the field as you type and keeps at most seven temporary glyphs for about half a second. Losing focus clears the trail. No typing history is saved, uploaded or included in postcards.
- **Media.** Bytecat checks whether a Windows media session is playing. It does not request media titles, record audio, use your microphone, or control playback.
- **Time and display.** The sky uses your computer's local time. Bytecat uses display information to place the widget. It does not request your location.

## Your controls and local storage

In **Settings** (the **Companion** tray menu in version 0.21.3), turn off **Follow pointer**, **Tap while typing**, **Special reactions**, or **Sing along with music**. Hide the widget to pause companion interactions. Choose **Exit Bytecat** to stop the app and release its in-memory readings and reaction state.

Bytecat saves your display preferences and icon selections locally in `sprites.ini`. The standalone desktop build uses `%LOCALAPPDATA%\Bytecat`. Windows may redirect this path for a packaged installation. Windows also manages the sign-in launch setting. Use **Reset Window Settings** to reset the layout or exit the app and remove the local settings file to clear its preferences.

### Desktop companion (0.23.0)

The random seed and a few memory fields are saved locally in `companion.seed` beside `sprites.ini`. These include the first meeting and first gift dates, a reunion flag, coffee stage and music flag, not an activity timeline. The seed is not derived from your hardware, account or typing. Reset Window Settings does not change it. If you regenerate your cat, the same file also holds the previous cat's seed and memory fields for one-step undo. Undo removes that extra record. A postcard contains the illustration and generated nickname. To clear the companion data, exit Bytecat and remove the seed file. Earlier preview files are not read by this version.

## Distribution and support

[Microsoft](https://privacy.microsoft.com/privacystatement) and [GitHub](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement) handle their own download and account information under their respective privacy policies.

For support or general privacy questions, open a [Bytecat issue](https://github.com/vanzue/Bytecat/issues). Issues are public. Please keep personal information and private screenshots out of your report.
