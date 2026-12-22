# Part 1 — USB Type-C Eyes (Blink, Sleep & Shake)

> **Sponsored by JLCPCB** — PCB prototyping & assembly support for this build series.

This is the minimal Part 1 firmware for the 2-part video:
- Power the ESP32-C3 SuperMini directly over USB Type-C from your PC.
- Automatic eye blinking + short-press manual blink.
- Long-press (`850 ms`) on `GPIO 20` to toggle sleep (`zZz`).
- Shake the MPU6050 to trigger shocked/frightened eyes.

## Sketch Folder
`firmware/part1_eyes/`
