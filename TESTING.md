# ElectrCar — Bench Test Guide

Milestone tests from the build plan. **Always start with wheels off the ground and max speed at 30%.**

## Prerequisites

```bash
source /Users/adarshj/.espressif/v6.0.1/esp-idf/export.sh
cd /Users/adarshj/Documents/electr
idf.py -p /dev/cu.usbserial-21130 flash monitor
```

Power ESP32 from USB. Connect 3.7 V battery to TB6612 `VM` only (see [HARDWARE.md](HARDWARE.md)).

---

## M1 — Motors off-car (bench)

**Goal:** Each motor spins forward and reverse.

### Via serial monitor + REST (phone on ElectrCar WiFi)

```bash
curl -X POST http://192.168.4.1/api/drive -H "Content-Type: application/json" -d '{"drive":30,"steer":0}'
curl -X POST http://192.168.4.1/api/drive -H "Content-Type: application/json" -d '{"drive":-30,"steer":0}'
curl -X POST http://192.168.4.1/api/drive -H "Content-Type: application/json" -d '{"drive":0,"steer":1}'
curl -X POST http://192.168.4.1/api/drive -H "Content-Type: application/json" -d '{"drive":0,"steer":-1}'
curl -X POST http://192.168.4.1/api/drive -H "Content-Type: application/json" -d '{"drive":0,"steer":0}'
```

**Pass:** Drive motor reverses direction; steer motor pulses ~250 ms each command.

### Via Bluetooth SPP (Android)

1. Pair with **adarsh_electro**
2. Open **Serial Bluetooth Terminal**
3. Connect SPP and send one JSON line per command:

```
{"drive":30,"steer":0}
{"drive":0,"steer":0}
```

---

## M2 — Drive motor on chassis (wheels up)

1. Mount drive motor; lift all wheels.
2. Connect phone to **ElectrCar** WiFi (password: `electr1234`)
3. Open `http://192.168.4.1`
4. Push joystick forward/back; verify smooth ramp and direction swap.
5. Release joystick — wheels must stop within 500 ms.

**Pass:** No unexpected full-speed bursts; E-stop button works.

---

## M3 — Steering on chassis

1. Wheels up; test left/right joystick edges.
2. Confirm steering pulses (not continuous stall).
3. If spring-return: wheels return toward center after pulse.

**Pass:** No motor stall longer than 400 ms.

---

## M4 — WiFi AP and web UI

1. Phone sees **ElectrCar** network.
2. `http://192.168.4.1` loads joystick UI.
3. Status shows **Connected**.

**Pass:** Page loads in Chrome on Android.

---

## M5 — Joystick drives car

1. Wheels on floor; **max speed slider at 30%**.
2. Drive forward, turn, reverse.
3. Tap **STOP** — immediate halt.
4. Walk away with finger off joystick — car stops.

**Pass:** Responsive control; auto-stop on release and disconnect.

---

## M6 — Range test

1. Drive car indoors 5–10 m from phone.
2. Verify commands remain responsive.
3. Turn off WiFi mid-drive — car must stop within 500 ms (idle timeout).

**Pass:** Acceptable latency; safe stop on disconnect.

---

## Voice (Phase 2)

On the web UI, hold **Hold to Talk** and say:

| Phrase | Expected |
|--------|----------|
| "forward" | Drive ~2 s then stop |
| "backward" | Reverse ~2 s |
| "left" / "right" | Steer pulse |
| "stop" | Immediate stop |
| "faster" / "slower" | Max speed ±10% |

Requires Chrome on Android with microphone permission.
