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

Do not flash this image to the master Teensy or to an unmodified stock LMN-3.

## Upstream origin

### Original LMN-3-Firmware documentation
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](https://www.gnu.org/licenses/gpl-3.0)

This repository contains the Teensy 4.1 firmware that sends MIDI data to the [LMN-3-DAW](https://github.com/FundamentalFrequency/LMN-3-DAW).

If you would like to support the project, please consider becoming a [sponsor](https://github.com/sponsors/stonepreston).

## Building

This project uses [PlatformIO](https://platformio.org/) as its build system. Please refer to the [documentation](https://docs.platformio.org/en/latest/) for instructions on how to get started if you are not familiar with it. This will generally amount to installing the PlatformIO plugin for your IDE and then using the PlatformIO plugin GUI to build and push the firmware to the Teensy via USB, similar to the way the Arduino IDE works. The `platformio.ini` file contains important configuration used by platformIO at build time. 

## Thanks
This project would not be possible without the following free and open source projects:

- [Control Surface](https://github.com/tttapa/Control-Surface)
- [PlatformIO](https://github.com/platformio)

[Control Surface](https://github.com/tttapa/Control-Surface) is the single greatest Arduino library I have ever seen. The amount of work that has gone into it is astounding. It is well tested, well documented, and a general pleasure to use in a world where most Arduino libraries leave you pulling your hair out. It has simplified what would be an extremely complex project and allowed the LMN-3 firmware to exist as a single source file. It is greatly appreciated.

