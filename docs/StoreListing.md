# Bytecat · Microsoft Store listing

## English (United States)

**Product name**

Bytecat

**Short description**

A desktop cat that knows how your PC feels. Watch live system stats on Windows 11 while your pixel cat reacts to your day.

**Description**

The little runner speeds up when your CPU gets busy. The cat above the charts follows your pointer, taps its paws as you type, and sings silently when music plays. After a long stretch of work, it might even bring you coffee.

Watch CPU, memory, graphics, disk activity, and network speeds from a corner of your desktop. A minute of history helps you spot a sudden spike. Keep just the rows you need or switch to Compact for a smaller view.

Try any of the 17 special reactions from the tray menu. Turn off individual interactions or use the sky on its own.

Choose Terminal, Midnight, Ember, or Graphite. Adjust the size, opacity, display, and corner. Click-through lets you keep working in the window underneath.

To get started, right-click the cat in the system tray. Press Ctrl+Alt+W to hide or show Bytecat and Ctrl+Alt+P to toggle click-through. Choose Exit Bytecat to stop the app.

GPU and disk temperature readings depend on your hardware and drivers. Some graphics counters may be unavailable. Bytecat works locally without an account. Keyboard reactions use event timing without reading typed text. Media reactions use playback status without recording audio or requesting titles.

**Suggested category**

Utilities & tools

**Search terms**

desktop widget, system monitor, CPU usage, GPU temperature, memory usage, network speed, pixel cat

[Privacy policy](https://github.com/vanzue/Bytecat/blob/main/docs/Privacy.md) · [Support](https://github.com/vanzue/Bytecat/issues)

## Screenshot captions

1. Graphite shows used RAM and VRAM, GPU and disk temperatures, and disk read and write speeds.
2. Terminal shows one minute of activity at a glance.
3. Midnight uses Compact mode to reduce the space occupied by each row.
4. Ember combines CPU and GPU history with compact memory gauges.

The images use the app's native renderer with sample readings on neutral backgrounds.

## Certification notes

Bytecat is a native Windows 11 desktop widget. The runFullTrust capability is needed to host its Win32 layered window and notification icon, register global shortcuts, and read local performance counters. The globalMediaControl capability is used only to check if a Windows media session is playing. The app never sends playback commands, requests metadata, or records audio.

Launch Bytecat from Start. The widget appears at the top right and is click-through by default. Right-click the cat in the notification area, including the hidden icons menu, to reach settings. Press Ctrl+Alt+W to hide or show it. Use Companion → Preview Special Reaction to inspect the animations without changing hardware or network state. Select Exit Bytecat to quit. No account or test credentials are needed. If testing alongside a standalone copy, exit the existing copy before launching this package.
