# Wireless Saturn controller

An original Sega Saturn controller (board **SEGA 171-6830B**) made wireless with an ESP32. Its chip is removed, and every button is wired directly to the ESP32.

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
