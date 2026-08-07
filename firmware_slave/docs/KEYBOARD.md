# Totem keyboard and control surface

This document describes the fixed Easy-Wire slave hardware and the safeguards
implemented by its Teensy 4.1 firmware.

## Fixed pinout

| Function | Teensy pins |
| --- | --- |
| Matrix rows | 24, 23, 34, 35, 28 |
| Matrix columns | 9, 8, 7, 4, 3, 2, 16, 17, 25, 33, 13, 41, 40, 36 |
| Encoder 1 | 5, 6 |
| Encoder 2 | 29, 30 |
| Encoder 3 / menu | 31, 32 |
| Encoder 4 | 26, 27 |
| Joystick X | A15 |
| Modulation potentiometer | A0 |
| OLED I2C | SDA 18, SCL 19; addresses 0x3C and 0x3D |
| Master MIDI link | Serial1, 2,000,000 baud |

Do not change these assignments without a matching wiring revision.

## MIDI routing

- note keys (matrix rows 3 and 4): channel 1;
- transport and function buttons (rows 0 to 2): CC on channel 2;
- encoders: relative CC values on channel 1;
- joystick: pitch bend on channel 1;
- modulation potentiometer: CC 1 on channel 1.

Serial1 carries raw MIDI bytes only. Human-readable diagnostics use the USB
serial monitor at 115200 baud, so text cannot corrupt the master MIDI stream.

## Keyboard safeguards

- Every matrix key has an independent 8 ms debounce timer.
- Note state is tracked so mode changes can release every active note.
- Leaving DAW or hardware-test mode sends CC 123 (All Notes Off).
- OLED rendering is not performed during normal DAW scanning.
- The joystick center is sampled 32 times at startup and uses a dead zone.
- Unused matrix positions use `-1`, outside the valid MIDI range.
- The installed 1N4148 diode per switch allows normal polyphonic chords without
  software anti-ghost filtering.

## Four encoder menu branches

Each EC11 rotary encoder owns one logical branch. Rotating an encoder selects
its branch, sends its relative MIDI CC and refreshes the OLED dashboard. Pressing
its integrated button also selects that branch.

| Encoder | Branch | Relative MIDI CC | Purpose |
| --- | --- | --- | --- |
| 1 | Performance | 74 | Performance parameters and octave status |
| 2 | Sound | 71 | Sound shaping |
| 3 | Sequencer | 91 | Sequencer controls |
| 4 | System | 7 | System/menu controls; long press exits DAW |

The branches are intentionally lightweight on the slave: the master remains the
source of truth for synthesis and sequencing parameters.

## Octave controls

The official LMN-3 matrix contains dedicated PLUS and MINUS switches at Row 0,
Columns 6 and 7. They continue to send their normal CC messages. Holding CONTROL
(Row 2, Column 3) while releasing PLUS or MINUS changes the note transposition
from -4 to +4 octaves. Active notes are released before a transposition change.

## Operating modes

1. **Menu:** encoder 3 selects an item; Row 0 / Column 13 validates it.
2. **DAW:** the complete matrix and all encoders continuously emit MIDI.
3. **Hardware test:** key coordinates, pins and codes appear on the OLED and USB
   serial monitor.
4. **Info:** local firmware information.

Hold Row 0 / Column 13 for 1.2 seconds in DAW mode, or 0.8 seconds in diagnostic
mode, to return to the menu.

## Validation checklist

After flashing, test in this order:

1. Boot with the joystick physically centered.
2. Select START DAW and verify every key produces one Note On and one Note Off.
3. Hold several notes, exit DAW, and verify no note remains sounding.
4. Rotate every encoder in both directions and verify relative CC messages.
5. Move and release the joystick; pitch bend must return to exactly 8192.
6. Test three-key and four-key combinations across different rows and columns.

If step 6 produces an extra note, inspect diode orientation or a solder bridge.
The LMN-3 design provides individual diodes, so correctly assembled hardware
should not require software chord rejection.

## Build and flash

From the repository root:

```powershell
pio run -d firmware_slave
pio run -d firmware_slave -t upload
```

The build output is `firmware_slave/.pio/build/teensy41/firmware.hex`.
