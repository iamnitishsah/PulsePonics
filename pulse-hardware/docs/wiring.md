# Wiring

Sensors run on **3V3**, except the pH module, which needs **5V**. ESP32 pins are not 5V tolerant (max 3.3 V on any input), so the pH module's `Po` output goes through a voltage divider before GPIO 34.

Board: 38-pin ESP32 DevKit (3V3 top-left, 5V bottom-left). Open `wiring.html` for the drawing.

Unplug USB before changing any wiring.

## Pin map

| ESP32 pin | Connected to | Notes |
|---|---|---|
| 3V3 | + rail | Powers every sensor |
| GND | − rail | Common ground for everything |
| GPIO 4 | DS18B20 DATA | 4.7 kΩ pull-up to 3V3 |
| GPIO 34 | pH module Po, through 4.7k / (2 × 4.7k) divider | ESP32 built-in ADC (ADC1). Input-only pin |
| 5V | pH module VCC (via breadboard row 51, not a rail) | USB 5 V. Only the pH module uses it |
| GPIO 21 (SDA) | BME280 SDA | I²C bus |
| GPIO 22 (SCL) | BME280 SCL | I²C bus |
| GPIO 2 | Onboard blue LED | Not used by firmware |
| *(optional)* GPIO 25 | Transistor switching EC board power | Only if probe interference needs it (Checkpoint 11); set `PIN_EC_POWER` in `config.h` |

## I²C addresses

| Device | Address | Set by |
|---|---|---|
| BME280 | `0x76` (some boards `0x77`) | SDO pin → GND gives `0x76` |

The firmware prints an I²C scan at every boot. If a device is missing from the scan, check its wiring before debugging code.

## DS18B20 (water temperature) ✅

| Probe wire | Connects to |
|---|---|
| Red | 3V3 |
| Black | GND |
| Yellow | GPIO 4 |
| 4.7 kΩ resistor | between Yellow (DATA) and 3V3 |

```
3V3 ───┬──────────── Red
     [4.7kΩ]
GPIO4 ─┴──────────── Yellow
GND ──────────────── Black
```

## BME280 (air temp, humidity, pressure): Checkpoint 7

| BME280 pin | Connects to |
|---|---|
| VIN / VCC | 3V3 |
| GND | GND |
| SCL | GPIO 22 |
| SDA | GPIO 21 |
| CSB *(6-pin boards only)* | 3V3 (selects I²C mode) |
| SDO *(6-pin boards only)* | GND (address `0x76`) |

At boot the scan prints the chip ID: **`0x60` = BME280**, **`0x58` = BMP280** (no humidity).

## pH module (blue PH-4502C type): Checkpoint 9

Header pins, left to right with the BNC socket at the top: `VCC  GND  GND  Po  V5  T1`.

| Module pin | Connects to |
|---|---|
| VCC | ESP32 **5V** |
| GND (either one) | GND |
| Po | 4.7 kΩ resistor → divider node |
| divider node | ESP32 **GPIO 34**, and two 4.7 kΩ in series → GND |
| V5, T1, side `GND T VCC` socket | not connected |
| BNC | pH probe |

```
VCC ── 5V
GND ── GND
Po ──[4.7 kΩ]──┬── GPIO 34
             [4.7 kΩ]
             [4.7 kΩ]
               │
              GND
```

Never connect `Po` straight to GPIO 34: on 5 V it can exceed 3.3 V. The divider (4.7k on top, 9.4k to GND) scales it by 2/3 (pH 7 ≈ 2.5 V at Po ≈ 1.65 V at GPIO 34). Calibration happens at GPIO 34, so the divider ratio needs no code. The blue trimmer sets the offset: in pH 7 buffer, turn it until `ph_mv` reads about 1650. Keep the probe bulb wet (KCl storage solution) at all times.

## EC board (DFRobot Analog EC Kit V2): Checkpoint 10

| Board pin | Connects to |
|---|---|
| + | 3V3 (or the switched supply, see Checkpoint 11) |
| − | GND |
| A (signal) | GPIO 35 (set `PIN_EC = 35` in `config.h`) |
| BNC | EC probe |

Output is 0–3.4 V.

## Probe interference: Checkpoint 11

With both probes in the same water, the EC probe can shift the pH reading.

1. Read pH with only the pH probe in the water.
2. Add the EC probe.
3. If pH moves by more than 0.1, fix it with a signal isolator (DFRobot DFR0504) on one probe, or by switching EC power through a transistor on `PIN_EC_POWER` (cheaper, less reliable).

Record the measured shift. It belongs in the report either way.
