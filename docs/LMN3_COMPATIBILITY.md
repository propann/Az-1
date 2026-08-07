# LMN-3 origin and Totem wiring authority

Totem reuses the general physical concept documented by the official
[LMN-3 Build Guide](https://github.com/FundamentalFrequency/LMN-3-Build-Guide):
a Teensy 4.1 control surface, mechanical switches with individual diodes, four
EC11 rotary encoders and a joystick.

The official project is useful historical and functional reference material. It
is **not the wiring reference for this unit**.

## Source of truth

The installed Totem Easy-Wire hardware has been validated as working. Its only
authoritative pin assignments are those in:

```text
firmware_slave/src/slave/config.h
```

The active firmware mapping is defined in:

```text
firmware_slave/src/main.cpp
```

Do not copy row pins, column pins, encoder order or empty matrix positions from
the upstream LMN-3 firmware into Totem. Any future wiring correction must be
based on a measurement performed on this physical unit.

## Confirmed Totem routing

| Function | Totem pins |
| --- | --- |
| Matrix rows | 24, 23, 34, 35, 28 |
| Matrix columns | 9, 8, 7, 4, 3, 2, 16, 17, 25, 33, 13, 41, 40, 36 |
| Encoder 1 | 5, 6 |
| Encoder 2 | 29, 30 |
| Encoder 3 | 31, 32 |
| Encoder 4 | 26, 27 |
| Joystick X | A15 |
| Modulation input | A0 |
| Internal master MIDI | Serial1 at 2,000,000 baud |

## Deliberate Totem design

- The Raspberry Pi is absent.
- A separate master Teensy owns synthesis, sequencing and audio.
- The controller Teensy sends MIDI over USB and Serial1.
- Two SSD1306 OLEDs provide the controller interface.
- Four encoder branches organize Performance, Sound, Sequencer and System.
- `CONTROL + encoder 1` changes octave without relying on assumed matrix keys.

## Upstream references

- [LMN-3 Build Guide](https://github.com/FundamentalFrequency/LMN-3-Build-Guide)
- [LMN-3 firmware](https://github.com/FundamentalFrequency/LMN-3-Firmware)

These links document the project ancestry only. Totem's local configuration is
the final authority for firmware behavior and wiring.
