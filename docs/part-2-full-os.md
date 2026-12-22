# Part 2 — Full DeskBuddyOS

> **Sponsored by JLCPCB** — From DIY Electronics Projects to Production-Ready PCB Layout.

Electronics DIY projects make it easy to build circuits, but turning a working design into a reliable,
manufacturable PCB requires time and expertise. Component placement, routing, signal
integrity, and thermal management all matter, while layout errors can lead to costly redesigns.
This is where professional PCB layout bridges the gap between a working circuit and a
production-ready board.

JLCPCB's [PCB layout service](https://design.jlcpcb.com?from=Tinkrwave) is built for exactly that transition. Upload your schematic and design
requirements, and our engineers provide a free review and quote within 3 hours before handling
component placement, routing, optimization, and DRC—delivering production-ready source files,
Gerber files, BOM, and CPL in as fast as 3 working days. Every layout is optimized for real
manufacturing constraints, with DFM optimization when you continue to PCB or PCBA
production at JLCPCB.

[Get free quote→](https://design.jlcpcb.com/quote?from=Tinkrwave_quote)

[Get $105 coupon→](https://jlcpcb.com/promotion/1776849103?from=Tinkrwave105)

This is the full Part 2 firmware building on Part 1:
- Rotary encoder menu (`GPIO 0`, `GPIO 3`) + push button (`GPIO 20`).
- `Mini DOOM` with compact glyph splash screen, wireframe walls, radar minimap, and masked sprites.
- `Super Mario`, `Flappy Bird`, `Dino Run`, `Spin Match`, `Focus Timer`, `Sand Timer`, `Desk Level`, `Alarm`, and `Stopwatch`.
- Speaker SFX on `GPIO 2` and 2-wire LED effects on `GPIO 10`.

Before flashing, update `WIFI_SSID` and `WIFI_PASS` in `firmware/part2_full/Config.h`.
