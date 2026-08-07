# Az-1 / Totem architecture

## The short version

Az-1 contains two Teensy 4.1 computers. They cooperate, but they do not run the
same program.

| Board | Role | Firmware | Main responsibility |
| --- | --- | --- | --- |
| Teensy MASTER | Instrument and audio workstation | `MicroDexed-touch/` | Synthesis, samples, effects, sequencers, touchscreen UI and audio output |
| Teensy SLAVE | Physical control surface | `firmware_slave/` | Keyboard matrix, buttons, encoders, joystick, OLEDs and MIDI transmission |

In other words: the **slave reads the musician**, while the **master makes the
music**.

```text
 Keys / buttons / encoders / joystick
                  |
                  v
       +-----------------------+
       | Teensy 4.1 SLAVE      |
       | Physical controller   |
       | - scans inputs        |
       | - debounces keys      |
       | - drives 2 OLEDs      |
       | - creates MIDI        |
       +-----------+-----------+
                   |
                   | Serial1 raw MIDI, 2 Mbaud
                   | (USB MIDI is also emitted)
                   v
       +-----------------------+
       | Teensy 4.1 MASTER     |
       | Audio workstation     |
       | - receives MIDI       |
       | - runs sequencers     |
       | - generates sound     |
       | - drives touchscreen  |
       +-----------+-----------+
                   |
                   v
            Audio output
```

## Master Teensy

The master runs the MicroDexed-touch based firmware. It is the actual musical
instrument. Its supported Totem build is the `totem_master` PlatformIO
environment, currently derived from the PSRAM capacitive-touch configuration.

Main functions:

- FM synthesis with Dexed engines;
- sample and drum playback;
- virtual-analog and Braids-based synthesis;
- effects and mixing;
- pattern and live sequencing;
- SD-card content management;
- capacitive touchscreen interface;
- MIDI reception from the slave;
- final audio generation.

Build from the repository root:

```powershell
pio run -e totem_master
```

Output:

```text
.pio/build/totem_master/mdt_TOTEM-MASTER_1_9_925.hex
```

Flash only this image to the **master Teensy**.

## Slave Teensy

The slave is the physical interface. It does not synthesize audio. It converts
the fixed controls into MIDI messages for the master and for an optional USB
host computer.

Main functions:

- scan the 5 x 14 switch matrix;
- emit notes, transport commands and control changes;
- read four rotary encoders;
- read the pitch joystick and modulation potentiometer;
- drive two SSD1306 OLED displays;
- provide menu and hardware-test modes;
- send MIDI simultaneously over USB and Serial1.

Build from the repository root:

```powershell
pio run -d firmware_slave
```

Output:

```text
firmware_slave/.pio/build/teensy41/firmware.hex
```

Flash only this image to the **slave Teensy**. Its fixed Easy-Wire pinout is
documented in [`../firmware_slave/docs/KEYBOARD.md`](../firmware_slave/docs/KEYBOARD.md).

## Communication contract

The slave sends standard MIDI messages on two outputs at the same time:

1. USB MIDI, useful for testing with a computer;
2. Serial1 at 2,000,000 baud, used by the internal master connection.

The Serial1 stream contains raw MIDI bytes only. Debug messages are written to
the separate USB serial monitor at 115200 baud.

| Source | MIDI message | Channel |
| --- | --- | --- |
| Musical keys | Note On / Note Off | 1 |
| Joystick | Pitch Bend | 1 |
| Modulation potentiometer | CC 1 | 1 |
| Encoders | Relative CC (`0x01` / `0x41`) | 16 (private panel protocol) |
| Function and transport buttons | CC 0 or 127 | 16 (private panel protocol) |

The master UART parser is explicitly configured for 2,000,000 baud. It consumes
channel 16 before the normal instrument routing, preventing panel controls from
changing Dexed 2 parameters accidentally. Notes, pitch bend and modulation remain
ordinary channel 1 MIDI messages.

The keyboard also transmits standard MIDI Active Sensing every 300 ms. Joystick
and modulation values are repeated every second, so master/slave boot order does
not leave the master with stale controller state.

## Boot and operating sequence

1. Power both Teensy boards with the joystick centered.
2. The slave samples the joystick center and initializes the matrix and OLEDs.
3. On the slave menu, use encoder 3 to select **START DAW**.
4. Validate with the Row 0 / Column 13 menu button.
5. The slave continuously scans the keyboard and sends MIDI to the master.
6. Hold the same menu button for 1.2 seconds to leave DAW mode safely.

On exit, the slave releases every tracked note and sends MIDI CC 123 so the
master cannot retain a hanging note.

## Flashing checklist

Before flashing, identify the USB cable belonging to each board. Never rely only
on the order in which serial ports appear.

### Master

```powershell
pio run -e totem_master
pio run -e totem_master -t upload
```

Expected result: touchscreen UI starts and audio engines become available.

### Slave

```powershell
pio run -d firmware_slave
pio run -d firmware_slave -t upload
```

Expected result: both OLEDs start and the local menu appears.

## Software protections in the slave

- independent 8 ms debounce for each matrix position;
- explicit Note On and Note Off generation;
- active-note tracking and emergency All Notes Off;
- no OLED transfer in the normal keyboard scan;
- joystick center calibration and dead zone;
- no text bytes in the internal MIDI stream;
- the original `DUMMY = 31` matrix sentinel, filtered before transmission.

## Fixed keyboard hardware

The Totem controller has individual matrix diodes, allowing normal polyphonic
chords without software anti-ghost filtering. Its installed Easy-Wire routing is
the only hardware reference. All active row and column assignments are defined
in `firmware_slave/src/slave/config.h`.

## Troubleshooting

### The OLED menu works but keys produce no sound

- Confirm that **START DAW** was selected.
- Test USB MIDI from the slave to separate keyboard scanning from the master link.
- Verify that the master is running `totem_master`, not the slave image.
- Check the Serial1 connection and common electrical ground.

### A note remains sounding

- Hold the menu key to leave DAW mode; this sends All Notes Off.
- Re-enter DAW and test the affected matrix coordinate in hardware-test mode.
- Inspect USB serial output for matching `DOWN` and `UP` events.

### Pitch changes while the joystick is centered

- Reboot without touching the joystick during startup calibration.
- Check the raw value in hardware-test mode.
- A mechanically unstable center can be compensated in software by increasing
  `JOYSTICK_DEADZONE`; no wiring change is required.

### Some three-key chords create an extra note

Because every switch has a diode, first inspect diode orientation, continuity and
solder bridges. Record the involved row/column coordinates in hardware-test mode.

## Source of truth

- master configuration: repository-root `platformio.ini`;
- slave configuration: `firmware_slave/platformio.ini`;
- slave pin assignments and MIDI constants: `firmware_slave/src/slave/config.h`;
- slave behavior: `firmware_slave/src/main.cpp`;
- keyboard validation: `firmware_slave/docs/KEYBOARD.md`.
