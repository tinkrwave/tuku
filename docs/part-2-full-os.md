# Part 2 — Full DeskBuddyOS

> **Sponsored by JLCPCB** — PCB prototyping & assembly support for this build series.

This is the full Part 2 firmware building on Part 1:
- Rotary encoder menu (`GPIO 0`, `GPIO 3`) + push button (`GPIO 20`).
- `Mini DOOM` with compact glyph splash screen, wireframe walls, radar minimap, and masked sprites.
- `Super Mario`, `Flappy Bird`, `Dino Run`, `Spin Match`, `Focus Timer`, `Sand Timer`, `Desk Level`, `Alarm`, and `Stopwatch`.
- Speaker SFX on `GPIO 2` and 2-wire LED effects on `GPIO 10`.

Before flashing, update `WIFI_SSID` and `WIFI_PASS` in `firmware/part2_full/Config.h`.
