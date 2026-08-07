# Clavier et surface de contrôle Az-1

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
- transport, function buttons and encoders: private Az-1 panel protocol on
  channel 16 (consumed by the master before normal synth routing);
- joystick: pitch bend on channel 1;
- modulation potentiometer: CC 1 on channel 1.

Serial1 carries raw MIDI bytes only. Human-readable diagnostics use the USB
serial monitor at 115200 baud, so text cannot corrupt the master MIDI stream.
The slave emits MIDI Active Sensing every 300 ms and refreshes joystick and
modulation state every second. This makes the link recover automatically when
the master finishes booting after the keyboard or either Teensy is restarted.

## Keyboard safeguards

- Every matrix key has an independent 8 ms debounce timer.
- Note state is tracked so mode changes can release every active note.
- Leaving DAW or hardware-test mode sends CC 123 (All Notes Off).
- OLED rendering is not performed during normal DAW scanning.
- The joystick center is sampled 32 times at startup and uses a dead zone.
- Unused matrix positions retain the original Az-1 `DUMMY = 31` sentinel and
  are filtered before MIDI transmission.
- The installed 1N4148 diode per switch allows normal polyphonic chords without
  software anti-ghost filtering.

## Four encoder menu branches

The left OLED displays encoders 1 and 2. The right OLED displays encoders 3 and
4. Each encoder has an independent menu and keeps its direct parameter as item
zero.

| Encoder | Branch | Direct relative CC | Direct purpose |
| --- | --- | --- | --- |
| 1 | Performance | 74 | Selected Dexed filter cutoff |
| 2 | Sound | 71 | Selected Dexed filter resonance |
| 3 | Sequencer | 91 | Selected Dexed reverb send |
| 4 | System | 7 | Selected Dexed volume |

A short press enters or validates. A long press returns to the direct parameter.
A second long press on encoder 4 while already on its direct parameter exits DAW
mode. The complete menu is documented in
[`../../docs/CONTROLLER_FEATURES.md`](../../docs/CONTROLLER_FEATURES.md).

The encoder wire format is signed-binary relative MIDI (`0x01` = +1,
`0x41` = -1). The master converts each step from the current parameter value,
so turning an encoder never jumps directly to 1 or 65.

The branches are intentionally lightweight on the slave: the master remains the
source of truth for synthesis and sequencing parameters.

## Octave controls

Hold CONTROL (Row 2, Column 3) and rotate encoder 1 to change transposition from
-4 to +4 octaves. This uses only the validated Az-1 controls and makes no
assumption about unused LMN-3 matrix positions. Active notes are released before
every transposition change.

## Operating modes

1. **Menu:** encoder 3 selects an item; Row 0 / Column 13 validates it.
2. **DAW:** the complete matrix and all encoders continuously emit MIDI.
3. **Hardware test:** key coordinates, pins and codes appear on the OLED and USB
   serial monitor.
4. **Info:** local firmware information.

In DAW mode, long-press encoder 4 to return to its direct volume page, then
long-press it again to leave DAW. Diagnostic mode retains its 0.8 second exit.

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
