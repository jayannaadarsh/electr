# electr — ESP32 Hardware Details

Information read directly from the connected board (via `esptool`).

**Last read:** June 2026  
**Serial port:** `/dev/cu.usbserial-21130`

---

## Chip (module)

| Property | Value |
|----------|--------|
| **Chip model** | ESP32-D0WDQ6-V3 |
| **Silicon revision** | v3.1 |
| **CPU** | Dual-core Xtensa LX6 (up to 240 MHz) |
| **Project CPU speed** | 160 MHz (current `sdkconfig`) |
| **Wireless** | Wi-Fi 802.11 b/g/n + Bluetooth Classic + BLE |
| **Crystal** | 40 MHz |
| **Package** | QFN 6×6 (common ESP32-WROOM module style) |

### What `ESP32-D0WDQ6-V3` means

| Code | Meaning |
|------|---------|
| **D0** | Dual-core, external flash (flash is on the module/board, not inside the chip die) |
| **WD** | Wi-Fi (+ Bluetooth) |
| **Q6** | 520 KB SRAM, 448 KB ROM |
| **V3** | 3rd-gen silicon (newer, generally more stable than early ESP32 revisions) |

---

## Flash memory

| Property | Value |
|----------|--------|
| **Detected flash size** | **4 MB** |
| **Flash voltage** | 3.3 V |
| **Project build setting** | 2 MB (in `sdkconfig`) |

The board has **4 MB flash**, but the project is currently configured for 2 MB. That is fine for this firmware — only a small portion is used. To match the hardware, set flash size to 4 MB in `idf.py menuconfig` → **Serial flasher config**.

---

## Identity & connection

| Property | Value |
|----------|--------|
| **MAC address (Wi-Fi / BT)** | `2c:bc:bb:81:68:20` |
| **MAC vendor** | Espressif (genuine Espressif chip) |
| **USB serial port** | `/dev/cu.usbserial-21130` |
| **USB bridge** | Likely CH340 or CP210x UART (typical for `usbserial-*` boards) |

> **Note:** The serial port name may change after unplugging/replugging USB. Run `ls /dev/cu.*` to find the current port.

---

## Dev board (inferred)

The exact **dev board brand/model** (e.g. ESP32 DevKitC vs a clone) cannot be read from software alone. Based on chip, flash, and testing:

- Standard **30/38-pin ESP32 dev board**
- ESP32-WROOM-style module (D0WDQ6)
- USB-to-serial for programming
- Onboard LED on **GPIO 5** (active-high on this board)
- 4 MB flash
- Classic Bluetooth discoverable as **`adarsh_electro`**

---

## Capabilities

This ESP32 supports:

- Wi-Fi (station / access point)
- Bluetooth Classic (enabled in current firmware)
- BLE (available, not enabled in current firmware)
- GPIO, ADC, I2C, SPI, UART, PWM, and other peripherals

---

## Re-read hardware info

With ESP-IDF environment active and the board connected via USB:

```bash
source /Users/adarshj/.espressif/v6.0.1/esp-idf/export.sh

# Chip info
python -m esptool --chip esp32 -p /dev/cu.usbserial-21130 chip-id

# Flash size
python -m esptool --chip esp32 -p /dev/cu.usbserial-21130 flash-id

# MAC address
python -m esptool --chip esp32 -p /dev/cu.usbserial-21130 read-mac
```

Replace `/dev/cu.usbserial-21130` with your current port if it differs.

---

## RC car retrofit

> **New to wiring?** Start with the step-by-step guide: [beginner_connection.md](beginner_connection.md)

### Teardown checklist

Complete these steps before wiring the TB6612FNG:

1. **Open the chassis** and photograph the original wiring.
2. **Battery** — Confirm 3.7 V single-cell Li-ion/LiPo. Mark **+** and **−** on the connector (red = +, black = −).
3. **Label motors** — Spin each by hand. The drive motor connects to the rear axle; the steering motor moves the front wheels.
4. **Steering type** — Most toy RC cars use **spring-return rack** steering: the motor pushes left/right, a spring returns to center when power is removed. If wheels spring back by themselves, use pulsed steering only.
5. **Remove old receiver PCB** — Keep the power switch, charging port, and motor wires.
6. **Record values** (fill in after inspection):

| Item | Your car |
|------|----------|
| Battery voltage | 3.7 V nominal |
| Battery connector | _JST / wires — mark polarity_ |
| Drive motor wires | _color → AO1/AO2_ |
| Steer motor wires | _color → BO1/BO2_ |
| Steering type | _spring-return / full-range_ |

### Dual-rail power (3.7 V battery)

| Rail | Source | Powers |
|------|--------|--------|
| **Motor rail** | Battery + → inline **1–2 A fuse** → TB6612 `VM` | Drive + steering motors |
| **Logic rail** | USB cable **or** 5 V boost from battery → ESP32 `5V`/`VIN` | ESP32 + TB6612 `VCC` + `STBY` |

**Required passives near TB6612:**

- 100 µF electrolytic + 0.1 µF ceramic across `VM` and `GND`
- Common ground: battery −, TB6612 `GND`, ESP32 `GND`

**Do not** power ESP32 from raw 3.7 V on the `3.3V` pin — dropout is too high for most onboard regulators.

### TB6612FNG wiring

| TB6612 pin | ESP32 / power | Function |
|------------|---------------|----------|
| `VM` | Battery + (fused) | Motor power |
| `VCC` | 3.3 V | Logic supply |
| `GND` | Battery − + ESP32 GND | Common ground |
| `STBY` | 3.3 V | Enable driver |
| `PWMA` | GPIO 25 | Drive PWM |
| `AIN1` | GPIO 26 | Drive direction |
| `AIN2` | GPIO 27 | Drive direction |
| `PWMB` | GPIO 14 | Steer PWM |
| `BIN1` | GPIO 12 | Steer left |
| `BIN2` | GPIO 13 | Steer right |
| `AO1` / `AO2` | Drive motor | |
| `BO1` / `BO2` | Steering motor | |

Avoid GPIO 0, 2, 15 (boot strapping) and GPIO 6–11 (flash). Onboard LED remains on GPIO 5.

### Optional hardware E-stop

Wire a momentary button between **GPIO 4** and **GND** (internal pull-up enabled in firmware). Press to immediately stop all motors.
