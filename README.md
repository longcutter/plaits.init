# plaits.init

Plaits for the Electrosmith patch.init(), with two presets and trigger outputs.

## Author

Emilie Gillet, port by Ewan Hemingway, presets and trigger outputs by longcutter

## Description

Work in progress port of Mutable Instruments Plaits to Patch.init(). 

Clone with `git clone --recurse-submodules`, or initialize an existing checkout
with `git submodule update --init --recursive`. Then build the tracked
dependencies and firmware together with `make`.

## Programming

The firmware uses the Daisy bootloader's `BOOT_SRAM` application type so the
Plaits chord engine is not constrained by the Patch SM's 128 KiB internal
flash. The application is stored in QSPI flash and copied into SRAM by the
bootloader when it starts.

### Install the bootloader once

Enter the STM32 ROM bootloader by holding BOOT while pressing and releasing
RESET, then run:

```sh
make program-boot
```

Alternatively, install it with the
[Daisy Web Programmer](https://electro-smith.github.io/Programmer/). This is
normally a one-time setup. Repeat it only if the Daisy bootloader is erased or
replaced, for example by programming a normal `BOOT_NONE` application into
internal flash, or if you intentionally want to update the bootloader.

`dfu-util` can report an error while requesting status after a successful
download and leave request because the board has already reset. If the entire
bootloader file was downloaded successfully, continue with the application
upload.

### Upload this application

For this and subsequent firmware uploads, do not enter the STM32 ROM
bootloader again:

1. Press and release RESET without holding BOOT.
2. During the Daisy bootloader's breathing-LED grace period, press BOOT without
   pressing RESET to keep the bootloader waiting.
3. Run `make program-dfu`.
4. Reset or power-cycle the Patch SM to start the application.

A Daisy bootloader upload reports a `Flash` interface, a 4096-byte transfer
size, and writes the application to `0x90040000`. If `dfu-util` instead reports
`Internal Flash` with a 1024-byte transfer size, the board is in the STM32 ROM
bootloader and cannot write that address. Press RESET alone and retry during
the Daisy bootloader grace period.

## Controls

| Pin Name | Pin Location | Function | Comment |
| --- | --- | --- | --- |
| CV_1 | C5 | Coarse Tuning | Sets the pitch of the oscillator |
| CV_2 | C4 | Harmonics | Harmonics |
| CV_3 | C3 | Timbre | Sets the pitch of the oscillator |
| CV_4 | C2 | Morph | Sets the pitch of the oscillator |
| B7 | B7 | Advance model | Cycles through the engines sequentially |
| B8 | B8 | Use Plaits LPG | As we can't detect if input is used, this toggle is used to signal "Trigger is patched" |
| Gate In 1 | B10 | Trigger LPG  | If toggle is active, trigger LPG |
| Gate In 2 | B9 | Advance model  | Advance the plait engine model |
| CV_5 | C6 | 1V/Octave Input | Musical pitch tracking input |
| CV_6 | C7 | Harmonics CV | Added to the CV_2 knob; 5 V covers the whole knob |
| CV_7 | C8 | Timbre CV | Added to the CV_3 knob; 5 V covers the whole knob |
| CV_8 | C9 | Morph CV | Added to the CV_4 knob; 5 V covers the whole knob |
| Audio Out Left | B2 | Main out | ... |
| Audio Out Right | C1 | Aux out | ... |

## Presets (modified version, 2026-12-31)

This copy is modified from hemmer/PlaitsPatchInit commit 11b97ab. Changes are in
`Plaits.cpp` and the new `panel.h` and `trigger_outs.h`; `test_panel.cpp` tests both on a computer:

```sh
g++ -std=c++17 test_panel.cpp -o /tmp/test_panel && /tmp/test_panel
```

- Tap B7: next sound (acts on release)
- Hold B7, flip B8, release: load preset UP or DOWN
- Hold B7 for 4 s until the LED blinks, flip B8, release: save to UP or DOWN
- Flip B8 alone: switch between TRIG and DRONE. At power-on, up is TRIG
- A preset holds the sound and TRIG/DRONE, not the knobs
- LED: short flash = loaded, long = saved, three quick blinks = empty preset
- The last sound picked with B7 or a preset returns at power-on
- The LED also blinks with TRIG in (Gate In 1), in both TRIG and DRONE
- CV_OUT_1 is TRIG OUT, a copy of TRIG in. Gate Out 1 is x2, Gate Out 2 is x3
- x2 and x3 use the time between the last two triggers, so they start on the
  second trigger, and are only even when the triggers are
- CV_1 covers four octaves, C2 to C6, instead of eight
- CV_7 and CV_8 now move timbre and morph. In the original they do nothing

## Synthesis models

The firmware includes all 24 models from the final Plaits v1.2 firmware. B7
and Gate In 2 advance through them in this order:

1. Virtual analog
2. Waveshaping
3. Two-operator FM
4. Granular formant
5. Additive
6. Wavetable
7. Chords
8. Speech
9. Granular cloud
10. Filtered noise
11. Particle noise
12. Inharmonic string
13. Modal resonator
14. Bass drum
15. Snare drum
16. Hi-hat
17. Virtual analog with VCF
18. Phase distortion / phase modulation
19. Six-operator FM: basses and synths
20. Six-operator FM: keyboards, strings and percussion
21. Six-operator FM: organs, pads, strings and brass
22. Wave terrain
23. String machine
24. Chiptune

The built-in factory patches are available in all three six-operator FM
models. Loading custom DX7 banks, wavetables or wave terrains through the
original module's audio data-transfer mechanism is not implemented on Patch
SM.

Chord-based models use Jon Butler's extended 17-chord table.

See the [official Plaits v1.2 release
notes](https://pichenettes.github.io/mutable-instruments-documentation/modules/plaits/firmware/)
for the controls and outputs of the eight additional models.

### License

This program is free software: you can redistribute it and/or modify it under the terms of the [GNU General Public License](https://www.gnu.org/licenses/gpl-3.0.en.html) as published by the [Free Software Foundation](https://www.fsf.org/), either version 3 of the License, or (at your option) any later version. The full text is in [LICENSE](LICENSE).

**Dependencies** included in the `eurorack` submodule (by Emilie Gillet) are licensed as follows

```

Copyright 2014-2019 Emilie Gillet.

Author: Emilie Gillet (emilie.o.gillet@gmail.com)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

See http://creativecommons.org/licenses/MIT/ for more information.


```
