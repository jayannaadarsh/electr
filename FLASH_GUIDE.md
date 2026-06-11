# electr — ESP32 Flash Guide

Quick reference for building and flashing this project on macOS.

**Project:** `/Users/adarshj/Documents/electr`  
**Target chip:** ESP32  
**ESP-IDF:** v6.0.1 (`/Users/adarshj/.espressif/v6.0.1/esp-idf`)  
**Serial port:** `/dev/cu.usbserial-21130` (yours may differ — see below)

---

## One-time setup

### 1. Install system tools (Homebrew)

```bash
brew install cmake dfu-util
```

### 2. Install ESP-IDF Python environment

Only needed once, or if `idf.py` reports a missing Python venv.

```bash
cd /Users/adarshj/.espressif/v6.0.1/esp-idf
./install.sh esp32
```

If install fails due to a corporate PyPI mirror (401 errors), use public PyPI:

```bash
cd /Users/adarshj/.espressif/v6.0.1/esp-idf
PIP_INDEX_URL=https://pypi.org/simple PIP_EXTRA_INDEX_URL=https://dl.espressif.com/pypi ./install.sh esp32
```

### 3. Activate ESP-IDF in your terminal

Run this in **every new terminal** before using `idf.py`:

```bash
source /Users/adarshj/.espressif/v6.0.1/esp-idf/export.sh
```

Optional — add to `~/.zshrc` so you can run `get_idf` anytime:

```bash
alias get_idf='source /Users/adarshj/.espressif/v6.0.1/esp-idf/export.sh'
```

---

## Find your serial port

Plug in the ESP32, then run:

```bash
ls /dev/cu.*
```

Look for something like `/dev/cu.usbserial-21130` or `/dev/cu.SLAB_USBtoUART`.  
Use that port in place of `/dev/cu.usbserial-21130` in the commands below.

---

## Everyday workflow

```bash
source /Users/adarshj/.espressif/v6.0.1/esp-idf/export.sh
cd /Users/adarshj/Documents/electr
idf.py build
idf.py -p /dev/cu.usbserial-21130 flash
```

Build + flash in one step:

```bash
source /Users/adarshj/.espressif/v6.0.1/esp-idf/export.sh
cd /Users/adarshj/Documents/electr
idf.py -p /dev/cu.usbserial-21130 flash
```

(`flash` automatically runs `build` first.)

---

## Serial monitor (view logs)

```bash
source /Users/adarshj/.espressif/v6.0.1/esp-idf/export.sh
cd /Users/adarshj/Documents/electr
idf.py -p /dev/cu.usbserial-21130 monitor
```

Exit monitor: **Ctrl + ]**

Build, flash, and monitor in one command:

```bash
idf.py -p /dev/cu.usbserial-21130 flash monitor
```

---

## After changing sdkconfig or Bluetooth settings

If you changed `sdkconfig.defaults` or switched chip target, do a full clean rebuild:

```bash
source /Users/adarshj/.espressif/v6.0.1/esp-idf/export.sh
cd /Users/adarshj/Documents/electr
idf.py fullclean
idf.py set-target esp32
idf.py -p /dev/cu.usbserial-21130 flash
```

---

## Using VS Code / Cursor (ESP-IDF extension)

The project is already configured in `.vscode/settings.json`. After opening the folder:

1. **ESP-IDF: Build your project**
2. **ESP-IDF: Flash your project**
3. **ESP-IDF: Monitor your device**

Or use the ESP-IDF toolbar buttons at the bottom of the window.

If flash fails with “port not found”, update `idf.port` in `.vscode/settings.json` to match your current `/dev/cu.*` device.

---

## What this firmware does

- **WiFi SoftAP** `ElectrCar` (password `electr1234`) — open `http://192.168.4.1` on your phone
- **Web joystick** + voice commands (hold mic button) over WebSocket
- **Bluetooth SPP** fallback — discoverable as **`adarsh_electro`**, send JSON lines
- **TB6612FNG** motor control: drive on GPIO 25–27, steer on GPIO 12–14
- **Safety:** 500 ms idle stop, optional E-stop on GPIO 4

See [TESTING.md](TESTING.md) for bench test steps and [HARDWARE.md](HARDWARE.md) for wiring.

---

## Troubleshooting

| Problem | Fix |
|--------|-----|
| `CMakeLists.txt not found` | Run commands from `/Users/adarshj/Documents/electr`, not a parent folder |
| `idf.py: command not found` | Run `source .../export.sh` first |
| Python venv missing | Re-run `./install.sh esp32` (see one-time setup) |
| Flash fails / port busy | Close serial monitor or other apps using the port; unplug and replug USB |
| Wrong serial port | Run `ls /dev/cu.*` and update the `-p` flag |
| LED not blinking | Onboard LED pin varies by board; this project uses GPIO 5 |
| BT not visible on iPhone | iOS often hides Classic BT devices; try Android or ask to switch to BLE |

---

## Useful extras

```bash
# Erase entire flash
idf.py -p /dev/cu.usbserial-21130 erase-flash

# Open menuconfig (Kconfig options)
idf.py menuconfig

# Show chip info while connected
python -m esptool --chip esp32 -p /dev/cu.usbserial-21130 chip_id
```
