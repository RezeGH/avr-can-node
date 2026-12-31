# AVR CAN Sensor Node

[![CI](https://github.com/RezeGH/avr-can-node/actions/workflows/ci.yml/badge.svg)](https://github.com/RezeGH/avr-can-node/actions/workflows/ci.yml)

A second field node for the [Industrial IoT Acquisition Node](https://github.com/RezeGH/industrial-iot-node): an **Arduino Uno programmed in bare-metal C** (no Arduino library, registers only) that samples a light sensor and publishes it on a **CAN bus** through an MCP2515 controller.

```mermaid
flowchart LR
    LDR[LDR sensor] -->|ADC A0| UNO[Arduino Uno<br/>bare-metal C]
    UNO -->|SPI 1 MHz| MCP[MCP2515<br/>CAN controller]
    MCP <-->|CAN 500 kbit/s| SN[SN65HVD230]
    SN <-->|TWAI| ESP[ESP32-C3<br/>FreeRTOS]
    ESP -->|Modbus TCP / Wi-Fi| PI[Raspberry Pi<br/>InfluxDB + Grafana]
```

## What it shows

- **Drivers written from the ATmega328P datasheet**: GPIO, 1 ms timer tick (Timer0 CTC), interrupt-driven UART with a lock-free ring buffer, ADC with oversampling and timeout, SPI master (1 MHz, robust with breadboard wiring).
- **MCP2515 CAN driver**: reset and presence check, bit timing for 500 kbit/s (8 or 16 MHz crystal), sequential buffer writes, two receive buffers with rollover, error counters (TEC/REC/EFLG).
- **Boot self-test**: one frame sent in loopback mode and compared byte for byte before going on the bus.
- **Robustness**: watchdog (250 ms), degraded mode when the CAN controller is missing, implausible frames rejected, sequence counter so the receiver detects lost frames.
- **Quality**: hardware-independent code unit-tested on the host (4,700+ checks), CI builds the firmware with warnings as errors.

Flash: 4.7 KB of 32 KB · RAM: 377 B of 2 KB.

## CAN protocol

| Frame | ID | DLC | Content |
|-------|----|-----|---------|
| Sensor | `0x120 + node id` (node id 0x00-0x7F) | 4 | light ‰ (uint16, big-endian), sequence counter, status flags (bit0 ADC fault, bit1 CAN errors) |
| Command | `0x200` | 2 | target node (`0xFF` = all), command (`1` = identify: LED blinks for 3 s) |

## Wiring

![Breadboard wiring: Arduino Uno, MCP2515 module, LDR and status LED](docs/wiring.jpg)

| MCP2515 module | Arduino Uno |
|----------------|-------------|
| VCC | 5V |
| GND | GND |
| CS | D10 |
| SO | D12 |
| SI | D11 |
| SCK | D13 |
| INT | D2 |

LDR: 5V → LDR → A0 → 10 kΩ → GND. Status LED: D7 → 220 Ω → LED → GND (the on-board LED shares D13 with SPI clock, so it is not used).

## Build and flash

Requires `avr-gcc`, `avrdude` and `make` (Windows: `winget install ZakKemble.avr-gcc`).

```
make                  # builds node.hex
make flash PORT=COM3  # uploads through the Uno bootloader
make test             # host unit tests (needs a native gcc)
```

Serial monitor at 115200 baud:

```
MCP2515 init: OK (CANSTAT=0x80, CNF2=0x90)
MCP2515 loopback self-test: OK
light=57.3% seq=12 tx=12 rx=0 busy=0 TEC=0 REC=0 EFLG=0x00
```

`busy` increasing means no other node acknowledges the frames, so the controller keeps retrying the first one and reports error counters (`REC`/`TEC`, `EFLG`): normal while the Uno is alone on the bus.

If init fails, the line shows the raw values read back over SPI: `CANSTAT=0x00` (nothing answers: power or wiring), or the same value for every register (commands not understood: check CS, SI and SCK). The node then keeps running in degraded mode.

## Roadmap

- [x] Bare-metal drivers, MCP2515 driver, loopback self-test, host tests, CI
- [ ] ESP32-C3 TWAI receiver, sensor value added to the Modbus register map and Grafana
- [ ] Hardware filters on the MCP2515, bus-off recovery
