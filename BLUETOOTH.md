# ElectrCar — Bluetooth Driving Guide

Drive the car from your phone over **Classic Bluetooth** (no WiFi needed).

**Device name:** `adarsh_electro`

---

## Step 1 — Flash Bluetooth-only firmware

This build turns **WiFi off** so Bluetooth is more stable (ESP32 uses one radio).

```bash
source ~/.espressif/v6.0.1/esp-idf/export.sh
cd ~/Documents/electr
idf.py -p /dev/cu.usbserial-21130 flash
```

Power the car from battery. The ESP32 should appear as **adarsh_electro** in Bluetooth settings.

---

## Step 2 — Pair your phone

1. Open **Settings → Bluetooth**
2. Turn Bluetooth **On**
3. Tap **adarsh_electro** and pair (no PIN on most phones)

---

## Step 3 — Install the control app

Install **Serial Bluetooth Terminal** by Kai Morich (free, Play Store).

Alternatives: any app that connects to **Classic Bluetooth SPP** and sends text lines.

---

## Step 4 — Connect in the app

1. Open **Serial Bluetooth Terminal**
2. Tap the **connect** icon (plug)
3. Choose **adarsh_electro**
4. Wait for **Connected**

You should see this message from the car:

```
ElectrCar ready
Send: F B L R FL FR S
```

When you send `F`, the app should reply `OK: F`. **If you don't see OK, the car did not get the command.**

---

## Step 5 — Simple drive commands

Type a command and press **Send** (or Enter):

| Key | Action |
|-----|--------|
| `F` | Forward |
| `B` | Back |
| `L` | Steer left |
| `R` | Steer right |
| `FL` | Forward + left |
| `FR` | Forward + right |
| `BL` | Back + left |
| `BR` | Back + right |
| `S` | **STOP** (all motors off) |
| `D60` | Set drive power to 60% (10–100) |
| `T100` | Set steer power to 100% (10–100) |

**Examples — send one line each:**

```
D60
T100
FL
```

Car drives forward-left. Send `S` to stop.

**Auto-stop:** If you send no command for **8 seconds**, motors stop (safety).

---

## Step 6 — Set up macro buttons (recommended)

So you don't type every time:

1. In Serial Bluetooth Terminal, open **⋮ menu → MACROS**
2. Add macros (one letter per macro, enable **send newline**):

| Macro | Text to send |
|-------|----------------|
| FWD | `F` |
| BACK | `B` |
| LEFT | `L` |
| RIGHT | `R` |
| FWD+LEFT | `FL` |
| FWD+RIGHT | `FR` |
| STOP | `S` |
| PWR | `D60` |

3. Go back to the terminal — macro keys appear at the bottom
4. Tap **PWR** once at start, then use **FWD**, **FL**, **FR**, **STOP**

### Keep driving while holding a button

Some app versions support **long-press repeat** on macros. If yours does:

- Set repeat interval to **300 ms**
- Long-press **FWD** or **FL** to keep moving

If not, tap **F** or **FL** every few seconds while driving (8 s safety window).

---

## Quick test (wheels up)

1. Connect Bluetooth in the app
2. Send: `D30` then `F` — rear motor should spin slowly
3. Send: `S` — motor stops
4. Send: `T50` then `L` — front steer motor should turn left
5. Send: `S`

---

## Troubleshooting

| Problem | Fix |
|---------|-----|
| Can't see adarsh_electro | Reboot car; check ESP32 has battery on JST + |
| Pairs but app won't connect | In app use **connect icon** (not just phone pairing). Pick **adarsh_electro** |
| Send F but no `OK: F` reply | Re-flash firmware; reconnect SPP in app (not only Settings pairing) |
| See OK but motor doesn't move | Check battery + wiring to VM and JST; try `D60` then `F` |
| Car moves then stops | Send `F` or `FL` again within 8 s, or use macro repeat |
| Too fast | Send `D30` or `D40` before driving |
| Steer weak | Send `T100` |
| Motors don't stop | Send `S` or disconnect Bluetooth (auto-stops) |

---

## Re-enable WiFi later

In `main/main.c`, change:

```c
#define ELECTR_WIFI_ENABLED 0
```

to `1`, rebuild, and flash. WiFi and Bluetooth will both run (WiFi may be less stable).
