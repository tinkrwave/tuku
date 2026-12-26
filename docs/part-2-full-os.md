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

Battery-powered **Tuku** build using a TP4056 charger, 3.7V 80mAh LiPo battery, DIY mouse-wheel rotary encoder, mini push button, status LED, shared I2C OLED/IMU, and a salvaged phone speaker driven by a transistor amplifier.

## Hardware Photos

| Mouse-Wheel Rotary Encoder | Build Photo 2 | Build Photo 3 |
| :---: | :---: | :---: |
| <img src="../assets/encoder.jpeg" alt="DIY Rotary Encoder from Mouse Wheel" width="260"/> | <img src="../assets/tuku-encoder.jpeg" alt="Encoder build" width="260"/> | <img src="../assets/tuku-eyes.jpeg" alt="Tuku Part 2 Build View 3" width="260"/> |

## Circuit Diagrams

| Main Full Circuit Diagram | Speaker Amplifier Circuit |
| :---: | :---: |
| <img src="../assets/part-2-circuit-main.jpeg" alt="Tuku Part 2 Full Circuit Diagram" width="420"/> | <img src="../assets/speaker-circuit.jpeg" alt="Tuku Part 2 Speaker Transistor Amplifier" width="420"/> |

## Pinout & Power Notes

| Subsystem | Connection | Notes |
| :--- | :--- | :--- |
| Power | TP4056 → 3.7V 80mAh LiPo → Power Switch | Verify battery protection cutoff & load current |
| SSD1306 OLED & MPU6050 | SDA: GPIO 4, SCL: GPIO 5 | Shared I2C bus |
| Mouse-Wheel Rotary Encoder | A: GPIO 0, B: GPIO 3, GND | Quadrature menu navigation |
| Mini Push Button | GPIO 20 to GND | Short press / long press |
| Status LED | GPIO 10 (with resistor) | Visual feedback |
| Modified Phone Speaker | GPIO 2 → NPN Transistor Amp | Common GND across MCU, amp, and battery |

This is the full Part 2 firmware building on Part 1:
- Rotary encoder menu (`GPIO 0`, `GPIO 3`) + push button (`GPIO 20`).
- `Mini DOOM` with compact glyph splash screen, wireframe walls, radar minimap, and masked sprites.
- `Super Mario`, `Flappy Bird`, `Dino Run`, `Spin Match`, `Focus Timer`, `Sand Timer`, `Desk Level`, `Alarm`, and `Stopwatch`.
- Speaker SFX on `GPIO 2` and 2-wire LED effects on `GPIO 10`.

Before flashing, update `WIFI_SSID` and `WIFI_PASS` in `firmware/part2_full/Config.h`.
