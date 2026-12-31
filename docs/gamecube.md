# Wireless GameCube controller

Version 1 is released. Version 2 (cable mode, Start to power on) is tested on real hardware.

Two ways to make a GameCube controller wireless with BluControl:

| | Version 1: Yakara style, with rumble ✅ | Version 2: cable mode, Start to power on ✅ |
|---|---|---|
| Controller board | components removed, as in Yakara's tutorial | **kept intact** |
| How the ESP32 reads the controller | buttons, sticks and triggers wired directly to the ESP32 | plays the console's role on the controller's data line (Joybus) |
| Rumble | driven by the ESP32 through the **BluPower GC** board (MOSFET) | driven by the controller itself, through the protocol |
| BluPower GC board | **fully populated** (regulator + rumble driver) | regulator only (U1, C1, C2, C3), no boost |
| Power switch | slide switch on the battery | **none**: Start powers on and off, nothing to drill in the shell |

## Version 1: Yakara style, with rumble

**If you followed [Yakara's GameCube tutorial](https://github.com/yakaracolombia/esp32-online-tool/blob/main/gamecube.md) and want rumble back, this is the method to use.** It keeps the same idea and the same wiring as the tutorial, and adds:
- **rumble**, through the [BluPower GC board](blupower.md), which drives the controller's motor from the battery. The board also replaces the ESP32 board's AMS1117 with a low-dropout regulator, which fixes Bluetooth disconnections on battery;
- a **blue LED** for BlueRetro mode;
- **pairing memory**: the controller remembers its host and reconnects to it;
- several fixes in the Switch and BLE libraries: a memory leak in the rumble handler, correct reading of Switch HD rumble, and the motor stopping if Bluetooth is lost.

### Downloads

From the [Releases](https://github.com/romquenin/BluControl-ESP32/releases) (latest release):

| File | Where |
|---|---|
| `BluControl_GameCube_v1.updpkg` | Wi-Fi update |
| `BluControl_GameCube_v1_FULL_0x0.bin` | first install or recovery over USB, at address **0x0** (Flash Download Tool: ESP32, 40 MHz, DIO) |

The partition table is the same as Yakara's firmware, so a controller already running it can be updated over Wi-Fi.

### Wiring

Follow Yakara's tutorial for the controller side (buttons, sticks, triggers). Then add the BluPower GC board as shown on [its page](blupower.md#wiring-gamecube-version-1): desolder the AMS1117 from the ESP32 board, battery → TP4056 → J1, J2 → 3V3 / IO23 / GND of the ESP32, J3 → rumble motor.

Pin assignment used by this firmware:

| Function | GPIO |
|---|---|
| A / B / X / Y | 14 / 27 / 2 / 15 |
| D-pad up / down / left / right | 5 / 19 / 17 / 18 |
| L / R (digital) / Z | 16 / 13 / 12 |
| Start | 21 |
| L / R analog triggers | 34 / 26 |
| Main stick X / Y | 35 / 32 |
| C-stick X / Y | 33 / 25 |
| **Rumble** (gate of the BluPower GC MOSFET) | **23** |
| Red LED (Switch mode) | 4 |
| Blue LED (BlueRetro mode) | 22 |

Do not use IO0 for the LED: the ESP32 reads it at boot, and pulling it low keeps the ESP32 in programming mode.

### Using it

| Action | How |
|---|---|
| Change mode | hold **Z + Start** for 5 s (red LED = Switch, blue LED = BlueRetro) |
| Wi-Fi update | hold **Z + Start** while switching on, about 6 s, then join the "BluControl OTA" network and open http://192.168.4.1 |
| Erase pairings | hold **X + Y** while switching on, about 1 s. The LEDs blink 6 times |

After a Wi-Fi update, the controller restarts in Switch mode. Hold Z + Start for 5 s to go back to BlueRetro mode.

## Version 2: cable mode, Start to power on

The controller board stays intact. The ESP32 solders on the holes of the original cable and talks to the controller over Joybus, like a GameCube does. The Nintendo chip still handles buttons, sticks, analog triggers and rumble. There is no power switch: Start powers the controller on and off, and the ESP32 cuts the controller's power during sleep.

Tested on real hardware (December 2026, DOL-003 with chip CNT-DOL BU9595K): Switch mode and BlueRetro mode, all buttons, sticks and triggers.

### Downloads

| File | Where |
|---|---|
| `BluControl_GC_Start_v1.updpkg` | Wi-Fi update |
| `BluControl_GC_Start_v1_FULL_0x0.bin` | first install or recovery over USB, at address **0x0** |

To build it yourself: `./build.sh gamecube_cable_start`.

### Wiring

![GameCube cable mode wiring](images/gamecube_cable_start_wiring.jpg)

The 6 cable holes are numbered J1.1 to J1.6 by Nintendo, J1.1 on the right (small ↓ mark near C2). The two green holes on the left go to the rumble motor: leave them alone.

| Hole | Original wire | Signal | To |
|---|---|---|---|
| J1.1 | blue | 3.43 V logic | **IO25** (the ESP32 powers the controller) |
| J1.2 | yellow | 5 V rumble | battery + (TP4056 OUT+ / BluPower J1.1), no boost |
| J1.3 | red | data | **IO21**, with **1 kΩ between IO21 and IO25** |
| J1.4 | green | logic ground | GND |
| J1.5 | white | rumble ground (separate on the board) | GND |
| J1.6 | black | shield, tied to J1.4 | GND |

ESP32 side, 7 pins: 3V3 (BluPower J2.1), GND (BluPower J2.3), IO25, IO21, IO32 (Start), IO4 and IO33 (red and blue LEDs through 1 kΩ, common anode on 3V3). EN: 10 kΩ to 3V3 (a 100 nF to 1 µF capacitor to GND is optional).

**Start** is wired straight to IO32, so it can wake the ESP32. Its link to the controller chip must be cut, or the unpowered chip would pull Start low and wake the ESP32 by itself. The cleanest way: lift **pin 30** of the chip (left side, just above pin 31, which is 3.3 V) and solder the IO32 wire on its pad, or on the half of the Start (MENU) comb that does not beep with ground. The firmware ignores the chip's own Start bit.

![GameCube chip, Start pin](images/gamecube_start_pin.jpg)

Pinout from [Yakara's diagram](https://github.com/yakaracolombia/esp32-online-tool/blob/main/gamecube.md). On the left side of the chip: 23 Left, 24 Up, 26 Right, 28 Down, 30 Start, 31 3.3 V. Check with a multimeter before lifting anything.

### Before soldering: checks

- **Hole order:** J1.4 and J1.6 must beep together (logic ground). J1.5 does not beep with them: it is the rumble ground, still tie it to GND. If the right-hand holes beep together instead, the order is reversed: do not solder.
- **Current draw:** the controller takes about **3.6 mA** at idle, little enough for a GPIO to power it. Left powered during sleep, it would drain a 1000 mAh battery in about ten days, which is why IO25 cuts it.
- **Neighbouring holes:** J1.1, J1.2 and J1.3 are next to each other. A solder bridge between J1.2 (battery) and J1.3 (data) would put the battery voltage on IO21. Check that they do not beep together.

### Using it

| Action | Gesture |
|---|---|
| Power on | hold Start 5 s |
| Power off | hold Start alone 5 s (also after 5 min without a connection) |
| Switch ↔ BlueRetro mode | Z + Start 5 s while on. Red LED: Switch, blue LED: BlueRetro |
| Wi-Fi update | at power-on, keep holding Start for 10 s |
| Erase pairings (BlueRetro mode) | hold X + Y while the controller powers on. The LEDs blink 6 times |
| Recovery | no controller read for 20 s: Wi-Fi update mode opens |

When it wakes up, keep off the sticks for half a second: the controller calibrates them at power-on. Holding Z blocks the Start power-off, so Z + Start never switches the controller off.

After changing mode, if BlueRetro does not connect: switch the controller off, power the console off and on, then switch the controller on again.

### Build tips

- **D-pad dead once the shell is closed:** aftermarket replacement membranes are often too flat for the GameCube D-pad. Swapping in another D-pad and its membrane fixed it on our controller.
- Serial monitor at 115200: `GC_JOYBUS: Pad found: id 09 00 20` (official controller), then one `Buttons` line per change.

## Credits

[Yakara](https://github.com/yakaracolombia), for the original [GameCube wireless tutorial](https://github.com/yakaracolombia/esp32-online-tool/blob/main/gamecube.md) with BluControl. Version 1 builds on it.
