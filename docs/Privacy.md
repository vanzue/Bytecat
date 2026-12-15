# Bytecat privacy policy

Effective December 15, 2026 · Windows desktop app

Bytecat works on your device. It does not require an account, display ads, include analytics, or transmit your readings or interactions to the developer or third parties.

## What the widget uses

- **System readings.** Bytecat asks Windows for CPU, memory, graphics, disk, temperature, battery, and network information. It uses transfer counters and the Windows connectivity status. It does not inspect network traffic contents or contact an external server to test your connection. Charts keep up to one minute of readings in memory.
- **Keyboard and mouse.** To animate the cat, Bytecat uses the timing of keyboard activity, recent pointer positions and movement, and time since the last input. It does not open key event payloads, read typed text, or save a history of your movements.
- **Media.** Bytecat checks whether a Windows media session is playing. It does not request media titles, record audio, use your microphone, or control playback.
- **Time and display.** The sky uses your computer's local time. Bytecat uses display information to place the widget. It does not request your location.

## Your controls and local storage

Under **Companion**, turn off **Follow Mouse Movement**, **Tap Paws While Typing**, **Play Special Reactions**, or **Sing Along with Media**. Hide the widget to pause companion interactions. Choose **Exit Bytecat** to stop the app and release its in-memory readings and reaction state.

Bytecat saves your display preferences and icon selections locally in `sprites.ini`. The standalone desktop build uses `%LOCALAPPDATA%\Bytecat`. Windows may redirect this path for a packaged installation. Windows also manages the sign-in launch setting. Use **Reset Window Settings** to reset the layout or exit the app and remove the local settings file to clear its preferences.

## Distribution and support

[Microsoft](https://privacy.microsoft.com/privacystatement) and [GitHub](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement) handle their own download and account information under their respective privacy policies.

For support or general privacy questions, open a [Bytecat issue](https://github.com/vanzue/Bytecat/issues). Issues are public. Please keep personal information and private screenshots out of your report.
