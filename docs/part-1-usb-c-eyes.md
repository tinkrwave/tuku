# Tuku — Part 1: USB-C OLED Eyes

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

Direct USB Type-C power, reactive blinking eyes, long-press sleep mode (`zZz`), and MPU6050 shake detection on the ESP32-C3 SuperMini.

## Hardware & Wiring Gallery

## Build Photos & Circuit Diagram

| Photo 1 | Photo 2 | Photo 3 |
| :---: | :---: | :---: |
| <img src="../assets/tuku1.jpeg" alt="Tuku Part 1 Build View 1" width="260"/> | <img src="../assets/tuku-sleep.jpeg" alt="Tuku Part 1 Build View 2" width="260"/> | <img src="../assets/tuku-side.jpeg" alt="Tuku Part 1 Build View 3" width="260"/> |

<div align="center">
  <img src="../assets/part1-circuit.jpeg" alt="Tuku Part 1 Circuit Diagram" width="780"/>
  <br/>
  <sub><sub><b>Circuit Diagram:</b> ESP32-C3 SuperMini wired to SSD1306 OLED, MPU6050, and transparent LED fidget switch.</sub></sub>
</div>

## Pinout (Part 1)

| Component | ESP32-C3 Pin | Notes |
| :--- | :--- | :--- |
| SSD1306 OLED (128x64 I2C) | SDA: GPIO 4, SCL: GPIO 5 | Shared I2C bus, 3V3 VCC |
| MPU6050 IMU | SDA: GPIO 4, SCL: GPIO 5 | Shared I2C bus, 3V3 VCC |
| Fidget Switch (Clicky) | GPIO 20 | Active-low with internal pull-up to GND |
| Switch LED (Transparent) | GPIO 10 | Check resistor/drive limits before soldering |

This is the minimal Part 1 firmware for the 2-part video:
- Power the ESP32-C3 SuperMini directly over USB Type-C from your PC.
- Automatic eye blinking + short-press manual blink.
- Long-press (`850 ms`) on `GPIO 20` to toggle sleep (`zZz`).
- Shake the MPU6050 to trigger shocked/frightened eyes.

## Sketch Folder
`firmware/part1_eyes/`
