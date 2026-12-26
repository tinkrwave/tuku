# tuku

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

An open-source, modular virtual desktop companion OS built in **Arduino C++** for the **ESP32-C3 SuperMini** and **dual-color (Yellow/Blue) 0.96" SSD1306 OLED** displays.
| Concept Build | Original Build View |
| :---: | :---: |
| <img src="assets/tuku-concept.jpeg" alt="Tuku Part 2 Build View 2" width="390"/> | <img src="assets/tuku-eyes.jpeg" alt="Tuku Part 2 Build View 3" width="390"/> |

## Two-Part Video & Code Series
- **Part 1 — USB-C Eyes (`firmware/part1_eyes/`):** Direct USB Type-C power from PC, automatic blinking, manual blink on short click, long-press to sleep (`zZz`), and MPU6050 shake detection for shocked eyes.
  - Guide: [docs/part-1-usb-c-eyes.md](docs/part-1-usb-c-eyes.md)
  - Tag: `v1.0-part1`
- **Part 2 — Full DeskBuddyOS (`firmware/part2_full/`):** Rotary encoder menu, `Mini DOOM` (compact glyph splash, wireframe walls, radar minimap, masked sprites), `Super Mario`, `Flappy Bird`, `Dino Run`, `Spin Match`, `Focus Timer`, `Sand Timer`, `Desk Level`, `Alarm`, `Stopwatch`, and speaker SFX.
  - Guide: [docs/part-2-full-os.md](docs/part-2-full-os.md)
  - Tag: `v2.0-part2`

## Hardware & Pinout (ESP32-C3 SuperMini)
| Component | Pin | ESP32-C3 SuperMini | Notes |
| :--- | :--- | :--- | :--- |
| Mouse Wheel Encoder | `A` / `B` | **GPIO 0** / **GPIO 3** | Center pin (`C`) to `GND` |
| SSD1306 OLED (`0x3C`) | `SDA` / `SCL` | **GPIO 4** / **GPIO 5** | Dual-color 128x64 I2C (`3V3`) |
| MPU6050 IMU (`0x68`) | `SDA` / `SCL` | **GPIO 4** / **GPIO 5** | Shared I2C bus (`3V3`) |
| 2-Wire Multi-Mode LED | `+` / `-` | **GPIO 10** / `GND` | Optional `100R` series resistor |
| Tactile Push Button | `Leg 1` / `Leg 2` | **GPIO 20** / `GND` | Internal pull-up |
| Speaker | `+` / `-` | **GPIO 2** / `GND` | Part 2 audio |

## Repository Layout
```text
tuku/
├── assets/
│   ├── encoder.jpeg
│   ├── part-2-circuit-main.jpeg
│   ├── part1-circuit.jpeg
│   ├── speaker-circuit.jpeg
│   ├── tuku-concept.jpeg
│   ├── tuku-eyes.jpeg
│   ├── tuku-side.jpeg
│   ├── tuku-sleep.jpeg
│   ├── tuku-encoder.jpeg
│   └── tuku1.jpeg
├── docs/
│   ├── part-1-usb-c-eyes.md
│   └── part-2-full-os.md
├── firmware/
│   ├── part1_eyes/
│   └── part2_full/
└── README.md
```
