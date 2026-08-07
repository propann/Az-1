# LMN-3 compatibility notes

Totem reuses the physical controller described by the official
[LMN-3 Build Guide](https://github.com/FundamentalFrequency/LMN-3-Build-Guide)
and the mapping from the official
[LMN-3 Firmware](https://github.com/FundamentalFrequency/LMN-3-Firmware).

## Confirmed original hardware

- one Teensy 4.1 controller;
- 45 five-pin mechanical switches;
- four EC11 rotary encoders with push-buttons;
- one COM-09032 joystick;
- 49 individual 1N4148 matrix diodes;
- five matrix rows and fourteen matrix columns.

The original Raspberry Pi and HyperPixel screen are not part of Totem. Their
application/audio role is replaced by the separate Teensy master running the
MicroDexed-touch-based workstation.

## Electrical differences

| Original LMN-3 column | Original pin | Totem pin | Reason |
| --- | ---: | ---: | --- |
| Column 6 | 1 / TX1 | 16 | Frees Serial1 for master MIDI |
| Column 7 | 0 / RX1 | 17 | Frees Serial1 for master MIDI |
| Column 9 | 14 / A0 | 33 | Frees A0 for the modulation input |

All other row and column pins follow the official firmware.

## Matrix corrections carried into Totem

The upper musical row does not contain fourteen chromatic keys. Four PCB
positions are intentionally unused at columns 0, 4, 7 and 11. Totem marks these
positions with the out-of-range `DUMMY = -1` sentinel.

Row 0 columns 6 and 7 are the physical PLUS and MINUS keys. As in the official
firmware, holding CONTROL while using them changes octave transposition. Without
CONTROL they retain their normal CC 118 and CC 119 messages.

## Deliberate firmware differences

- MIDI is emitted over both USB and the internal 2 Mbaud Serial1 connection.
- Serial1 contains raw MIDI only; diagnostics use USB serial.
- Per-key debounce and active-note tracking are implemented locally.
- Two SSD1306 OLEDs replace the original Raspberry Pi display workflow.
- Four encoder-oriented menu branches organize Performance, Sound, Sequencer
  and System controls.
- The master Teensy, not a Raspberry Pi, owns synthesis, sequencing and audio.

## Sources reviewed

- [Official LMN-3 Build Guide README](https://github.com/FundamentalFrequency/LMN-3-Build-Guide/blob/main/README.md)
- [Official LMN-3 firmware mapping](https://github.com/FundamentalFrequency/LMN-3-Firmware/blob/main/src/main.cpp)
- [Official LMN-3 pin and CC configuration](https://github.com/FundamentalFrequency/LMN-3-Firmware/blob/main/src/config.h)
