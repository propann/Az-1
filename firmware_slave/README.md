# Az-1 Totem slave controller firmware

This directory contains the firmware for the **slave Teensy 4.1**, not the audio
engine. It scans the fixed keyboard and controls, drives the two OLED displays,
and sends MIDI to the separate master Teensy.

The master firmware lives in `../MicroDexed-touch/`. A complete explanation of
both boards is available in [`../docs/ARCHITECTURE.md`](../docs/ARCHITECTURE.md),
and the fixed keyboard pinout is documented in
[`docs/KEYBOARD.md`](docs/KEYBOARD.md).

Build this firmware from the repository root with:

```powershell
pio run -d firmware_slave
```

Do not flash this image to the master Teensy or to any controller whose wiring
has not been verified against `src/slave/config.h`.

## Project rule

This firmware follows the installed Totem hardware only. Do not import pinouts,
matrix layouts or encoder ordering from another project. When documentation and
the physical unit disagree, measure the Totem hardware and update the local
configuration deliberately.

## Dependencies

- [Control Surface](https://github.com/tttapa/Control-Surface)
- [U8g2](https://github.com/olikraus/u8g2)
- [PlatformIO](https://platformio.org/)

The firmware is distributed under the license included in this directory.

