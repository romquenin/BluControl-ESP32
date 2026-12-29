# Wireless Saturn controller

An original Sega Saturn controller (board **SEGA 171-6830B**) made wireless with an ESP32. Two ways to build it:
- **[Chip removed](#wiring)**: every button is wired directly to the ESP32 (14 wires). Firmware `saturn`.
- **[Original chip kept](#version-with-the-original-chip-kept)**: only 7 wires, on the holes of the original cable. Nothing to desolder on the controller board. Firmware `saturn_chip`.

Both builds work the same way (same gestures, same Switch layout).

Two modes:
- **Switch mode**: the controller is seen as a Nintendo Switch Pro Controller.
- **BlueRetro mode**: a generic Bluetooth gamepad for [BlueRetro](https://github.com/darthcloud/BlueRetro), on a Saturn or any other console.

There is no power switch: the controller is switched on and off with Start (software power, ESP32 deep sleep).

Tested on real hardware (December 2026): all buttons in Switch mode, including the Start combinations.

## Downloads

From the [Releases](https://github.com/romquenin/BluControl-ESP32/releases):

| File | Where |
|---|---|
| `BluControl_Saturn_v3.updpkg` | Wi-Fi update |
| `BluControl_Saturn_v3_FULL_0x0.bin` | first install or recovery over USB, at address **0x0** (Flash Download Tool: ESP32, 40 MHz, DIO) |

To build it yourself: `./build.sh saturn`.

## Hardware

| Part | Notes |
|---|---|
| ESP32-WROOM module (bare, removed from its dev board) | 10 kΩ between EN and 3V3 (required), 1 µF between EN and GND (recommended) |
| [BluPower GC](blupower.md), regulator part only (U1, C1, C2, C3) | J1.1 ← TP4056 OUT+ (no switch), J1.2 ← OUT−, J2.1 → 3V3, J2.3 → GND |
| LiPo battery + TP4056 charger | |
| RGB LED, common anode on 3V3 | red → 1 kΩ → IO4 (Switch mode), blue → 1 kΩ → IO33 (BlueRetro mode) |

Do not connect any LED directly to 3V3: it stays powered while the controller is off.

### Wiring

Remove the controller's chip. Each wire is soldered to a **pad of the removed chip**, not to the button contact itself.

![Saturn wiring](images/saturn_wiring.jpg)

*(Labels in French: HAUT = up, BAS = down, GAUCHE = left, DROITE = right, pastille = pad, masse = ground.)*

| Chip pad | Button | ESP32 |
|---|---|---|
| 1 | Down | IO27 |
| 2 | Left | IO26 |
| 3 | Up | IO25 |
| 4 | Right | IO22 |
| 5 | L | IO16 |
| 6 | Y | IO18 |
| 7 | R | IO13 |
| 8 | Z | IO23 |
| 9 | C | IO14 |
| 10 | B | IO12 |
| 11 | A | IO17 |
| 13 | X | IO19 |
| 14 | Start | IO32 |
| cable connector pin 1 (= pad 12) | Ground | GND |

Leave pads 15 to 24 unconnected. IO21 is not used. Start must be on **IO32**: it has to be an RTC GPIO to wake the ESP32 up.

## Version with the original chip kept

The Saturn pad's own chip (**SEGA 315-5789A**) stays on the board. The ESP32 plays the console: it drives the two select lines TH and TR, and reads the buttons four at a time on D0 to D3. Tested on real hardware (December 2026), on a Japanese white pad with coloured buttons (HSS-0101, board 171-6830B), with every button working.

### Downloads

| File | Where |
|---|---|
| `BluControl_Saturn_chip_v1.updpkg` | Wi-Fi update |
| `BluControl_Saturn_chip_v1_FULL_0x0.bin` | first install or recovery over USB, at address **0x0** |

To build it yourself: `./build.sh saturn_chip`.

### Wiring

Same parts as above (ESP32, BluPower regulator, TP4056, battery, LEDs). Remove the original cable, then solder 7 wires on its holes:

![Saturn wiring, chip kept](images/saturn_chip_kept_wiring.jpg)

| Hole (as printed on the board) | Original wire | Signal | 315-5789A pin | ESP32 |
|---|---|---|---|---|
| 1 | white | GND | 12 | GND |
| 2 | black | D0 | 17 | IO27 |
| 3 | green | D1 | 18 | IO14 |
| 4 | blue | VCC | 24 | 3V3 |
| 5 | brown | VCC (pin 6 of the plug, tied to hole 4 on the board) | 24 | nothing |
| 6 | grey | D2 | 19 | IO13 |
| 7 | yellow | D3 | 20 | IO32 |
| 8 | orange | TH (S0) | 22 | IO25 |
| 9 | red | TR (S1) | 23 | IO26 |

The hole numbers printed on the board do **not** follow the plug's pin order. Before soldering, check with a multimeter (continuity): each hole must beep with the chip pin given in the table. Chip pins 1 to 12 are on the bottom row, 13 to 24 on the top row (pin 13 = X, top right).

The pad is powered with **3.3 V** from the BluPower, never 5 V: the ESP32 inputs are not 5 V tolerant. The 315-5789A works fine at 3.3 V.

When idle, the ESP32 keeps TH=1 and TR=0, so D3 carries Start and D2 carries A. That way Start powers the controller on, wakes it from sleep, and Start + A works for the mode change and the Wi-Fi update. The pad stays powered while the ESP32 sleeps.

### Build tips (learnt the hard way)

- **Flash the ESP32 before soldering it.** It is much easier, and the firmware never drives a line the pad chip is driving.
- **Check the BluPower before connecting the ESP32**: battery on J1, nothing on J2, you must read 3.3 V on J2 and nothing may get warm. A wrong or fake regulator in U1 (it must be an AP2112K-3.3, pinout 1 VIN, 2 GND, 3 EN, 5 VOUT) can get hot enough to melt its own solder. C1 = 10 µF, C2 = 22 µF, C3 = 100 µF.
- **A short on 3V3 can lock the TP4056 protection**: its output drops (about 1.3 V) even after the short is gone. Plugging the USB-C cable in for a few seconds resets it.
- **A bare ESP32 module that has been overheated can bridge IO0, IO2 and IO4 under its shield** (adjacent pins of the ESP32 chip). With IO0 not high at boot, the ESP32 stays in download mode: the red LED glows dimly, IO4 and IO0 read about 1.2 V and nothing responds. Before wiring, check that IO0, IO2 and IO4 do not beep together. Fix: remove the shield, add flux, and run the iron along the chip pins.

## Using it

| Action | How |
|---|---|
| Power on | hold **Start 5 s** (the LED lights up). Released earlier, the controller goes back to sleep |
| Power off | hold **Start alone 5 s** (the LED blinks 3 times) |
| Auto power-off | 5 min without a connection |
| Change mode | hold **Start + A 5 s** while on. Red LED = Switch, blue LED = BlueRetro |
| Wi-Fi update | controller off: hold **Start + A 8 s** (LED on at 5 s, blinking at 8 s). Wi-Fi "BluControl OTA", password "BluControl", then http://192.168.4.1 |
| Leave update mode | **Start 5 s**, or by itself after 15 min |
| Forget all pairings (BlueRetro mode) | hold **Y + A** with Start while powering on: the controller forgets its pairings and takes a new Bluetooth identity |

After powering on, the controller first calls the last console it was paired with, then becomes visible to new ones.

### Switch mode

Buttons by position, like a Switch controller:

| Saturn | Switch |
|---|---|
| A | B |
| B | A |
| X | Y |
| Y | X |
| C | R |
| Z | L |
| L trigger | ZL |
| R trigger | ZR |
| Start (tap) | + |
| **Start + X** | − |
| **Start + R trigger** | Home |
| **Start + L trigger** | Capture |

**Start is sent on release.** A short tap on Start sends + when you let go. Held alone for more than 0.5 s, + stays pressed until release. When Start is used for a combination, + is never sent, so − and Capture are clean. Press the second button within 0.5 s of Start.

Do not hold a Start combination for 5 s: holding Start for 5 s powers the controller off.

### BlueRetro mode

The buttons keep the Saturn layout (A B C X Y Z L R in their usual places on a Saturn). Any button can be remapped in BlueRetro's web interface.

## Battery

Switched off, the controller should draw well under 0.1 mA (ESP32 deep sleep + BluPower regulator), so a charged battery should last months. If it empties in a few days, measure the current with the controller off: multimeter in mA, in series with the battery's + wire.
