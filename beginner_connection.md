# ElectrCar — Beginner Wiring Guide (Phase 1)

**For:** DFRobot FireBeetle ESP32 + TB6612FNG red breakout board + 3.7 V RC car battery + 2 motors

This is the **simplest safe setup** for your first test. You do **not** need a breadboard perfboard yet — just jumper wires.

> **Phase 1 rule:** ESP32 gets power from **USB**. Car battery powers **motors only**. This avoids confusing resets while you learn the wiring.

---

## What you need


| Item                                      | Why                                     |
| ----------------------------------------- | --------------------------------------- |
| FireBeetle ESP32                          | Brain (your black board)                |
| TB6612FNG module                          | Drives the 2 motors (your red board)    |
| 3.7 V battery from RC car                 | Powers motors                           |
| 2 motors from RC car                      | Drive + steering                        |
| ~10 jumper wires                          | Connect ESP32 ↔ TB6612                  |
| USB cable                                 | Power + program ESP32                   |
| Optional: small fuse (1–2 A) on battery + | Extra safety (can add after first test) |


**You do NOT need yet:** boost converter, capacitors, E-stop button (add those in phase 2).

---

## Know your boards (from your photos)

### FireBeetle ESP32 (black board)

Pins you will use — the number on the board **is** the GPIO number:


| Label on board | Use for                                     |
| -------------- | ------------------------------------------- |
| **3V**         | Power to motor driver logic                 |
| **G**          | Ground (connect everything’s negative here) |
| **25**         | → TB6612 `PWMA` (drive speed)               |
| **26**         | → TB6612 `AIN1` (drive direction)           |
| **27**         | → TB6612 `AIN2` (drive direction)           |
| **14**         | → TB6612 `PWMB` (steer speed)               |
| **12**         | → TB6612 `BIN1` (steer left)                |
| **13**         | → TB6612 `BIN2` (steer right)               |


Leave all other pins empty for now.

Micro-USB at the bottom = plug into computer or phone charger.

### TB6612FNG (red board)

**Left side (control inputs — connect to ESP32):**


| Label | Connect to       |
| ----- | ---------------- |
| PWMA  | ESP32 pin **25** |
| AIN2  | ESP32 pin **27** |
| AIN1  | ESP32 pin **26** |
| STBY  | ESP32 pin **3V** |
| BIN1  | ESP32 pin **12** |
| BIN2  | ESP32 pin **13** |
| PWMB  | ESP32 pin **14** |
| GND   | ESP32 pin **G**  |


**Right side (power + motors):**


| Label | Connect to                    |
| ----- | ----------------------------- |
| VM    | Battery **+** (red wire)      |
| VCC   | ESP32 pin **3V**              |
| GND   | ESP32 pin **G**               |
| AO1   | Drive motor wire 1            |
| AO2   | Drive motor wire 2            |
| BO1   | Steer motor wire 1            |
| BO2   | Steer motor wire 2            |
| GND   | ESP32 pin **G** (same ground) |


If your TB6612 has **two GND pins**, both go to the same ESP32 **G** pin.

---

## Phase 1 wiring — 12 connections only

Do these **in order**. Double-check each wire before moving on.

### Step 1 — Ground first (most important)

```
Battery (−) black  ──────►  TB6612 GND
                                │
ESP32 G  ───────────────────────┘
```

All negatives must meet at one place. If ground is wrong, nothing works safely.

### Step 2 — Power the motor driver logic

```
ESP32 3V  ──────►  TB6612 VCC
ESP32 3V  ──────►  TB6612 STBY
```

`STBY` must be connected to **3V** or the driver stays asleep and motors will not move.

### Step 3 — Motor battery (motors only)

```
Battery (+) red  ──────►  TB6612 VM
```

**Do not** connect battery + to ESP32 yet in phase 1. ESP32 uses USB.

### Step 4 — ESP32 control wires (signal only)


| From (ESP32) | To (TB6612) |
| ------------ | ----------- |
| 25           | PWMA        |
| 26           | AIN1        |
| 27           | AIN2        |
| 14           | PWMB        |
| 12           | BIN1        |
| 13           | BIN2        |


These are **small signal wires** — they only tell the chip what to do. They do not power the motors.

### Step 5 — Motors


| TB6612    | Motor                          |
| --------- | ------------------------------ |
| AO1 + AO2 | **Drive** motor (rear wheels)  |
| BO1 + BO2 | **Steer** motor (front wheels) |


**Not sure which wire is + or −?** For a first test it is OK — if a motor spins backward, swap its two wires on AO1/AO2 (or BO1/BO2).

### Step 6 — ESP32 power

Plug **USB** into the FireBeetle. You should see the board power on.

---

## Simple picture of the whole setup

```
                    ┌─────────────────────┐
   USB power ──────►│  FireBeetle ESP32   │
                    │                     │
                    │  3V ────────┬───────┼──► TB6612 VCC
                    │             └───────┼──► TB6612 STBY
                    │  G ─────────────────┼──► TB6612 GND
                    │  25 ────────────────┼──► TB6612 PWMA
                    │  26 ────────────────┼──► TB6612 AIN1
                    │  27 ────────────────┼──► TB6612 AIN2
                    │  14 ────────────────┼──► TB6612 PWMB
                    │  12 ────────────────┼──► TB6612 BIN1
                    │  13 ────────────────┼──► TB6612 BIN2
                    └─────────────────────┘

   Battery (+) ─────────────────────────────► TB6612 VM
   Battery (−) ─────────────────────────────► TB6612 GND (and ESP32 G)

   Drive motor ◄──── AO1 / AO2 ──── TB6612
   Steer motor ◄──── BO1 / BO2 ──── TB6612
```

---

## Before you turn anything on

- Battery **−** connected to **G** (ground)
- Battery **+** goes only to **VM** (not to ESP32)
- ESP32 powered by **USB** (not battery JST yet)
- **STBY** wired to **3V**
- Motors are **off the ground** (lift the car or remove motors for first spin test)
- No bare wires touching each other

---

## First test (after flashing firmware)

See [FLASH_GUIDE.md](FLASH_GUIDE.md) to flash, then [TESTING.md](TESTING.md) for full steps.

**Quick version:**

1. Flash ESP32 while USB is plugged in
2. Connect phone to WiFi **ElectrCar** (password `electr1234`)
3. Open **[http://192.168.4.1](http://192.168.4.1)**
4. Touch joystick gently — drive motor should spin (wheels up!)
5. Tap **STOP** — motor must stop

Max speed starts at **30%** in the app — good for learning.

---

## Common beginner mistakes


| Mistake                            | What happens                  | Fix                                         |
| ---------------------------------- | ----------------------------- | ------------------------------------------- |
| Forgot **STBY** → 3V               | Motors never move             | Wire STBY to 3V                             |
| No common **G** ground             | Random behavior / no response | Tie battery −, TB6612 GND, ESP32 G together |
| Battery + to ESP32 pin             | Can damage board              | Phase 1: USB only for ESP32                 |
| VM not connected                   | Motors dead                   | Battery + → VM                              |
| Motors on the floor for first test | Car drives off table          | Lift wheels first                           |


---

## Phase 2 (later — not needed day one)

When basic control works, you can add:

1. **Fuse** on battery + before VM
2. **100 µF + 0.1 µF capacitors** across VM and GND (smoother motor starts)
3. **Battery into FireBeetle JST** (+/−) so the car runs without USB — FireBeetle has a built-in LiPo charger; still share **G** with TB6612
4. **E-stop button** from GPIO **4** to **G** (optional safety)

Details: [HARDWARE.md](HARDWARE.md)

---

## Wire checklist (print and tick off)


| #   | From        | To          | Done |
| --- | ----------- | ----------- | ---- |
| 1   | Battery −   | TB6612 GND  | ☐    |
| 2   | Battery −   | ESP32 G     | ☐    |
| 3   | ESP32 3V    | TB6612 VCC  | ☐    |
| 4   | ESP32 3V    | TB6612 STBY | ☐    |
| 5   | Battery +   | TB6612 VM   | ☐    |
| 6   | ESP32 25    | TB6612 PWMA | ☐    |
| 7   | ESP32 26    | TB6612 AIN1 | ☐    |
| 8   | ESP32 27    | TB6612 AIN2 | ☐    |
| 9   | ESP32 14    | TB6612 PWMB | ☐    |
| 10  | ESP32 12    | TB6612 BIN1 | ☐    |
| 11  | ESP32 13    | TB6612 BIN2 | ☐    |
| 12  | Drive motor | AO1 + AO2   | ☐    |
| 13  | Steer motor | BO1 + BO2   | ☐    |
| 14  | USB cable   | FireBeetle  | ☐    |


**Total: 14 connections** — that is the whole phase 1 setup.