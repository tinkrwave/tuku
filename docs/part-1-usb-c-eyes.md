# Part 1 — USB Type-C Eyes (Blink, Sleep & Shake)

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

This is the minimal Part 1 firmware for the 2-part video:
- Power the ESP32-C3 SuperMini directly over USB Type-C from your PC.
- Automatic eye blinking + short-press manual blink.
- Long-press (`850 ms`) on `GPIO 20` to toggle sleep (`zZz`).
- Shake the MPU6050 to trigger shocked/frightened eyes.

## Sketch Folder
`firmware/part1_eyes/`
