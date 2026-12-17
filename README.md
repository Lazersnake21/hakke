# HAKKE

![HAKKE's main page on the FM-1](docs/img/screen-main.png)

HAKKE is free, open-source firmware that turns the M-VAVE FM-1 into a 90s Rotterdam gabber groovebox. Techno sounds are there as an option: acid, schranz and hard industrial for 134–150 BPM.

- A straight 16-step sequencer with ten parts: KICK, SNARE, CLAP, HAT, OPEN, BREAK, HOOVER, STAB, LEAD and FX.
- Eight song slots, each with four sections (A–D). SAVE writes the song to flash and checks it, and it's still there after a power cycle.
- Twelve two-bar drops, or RANDOM, each one leading into the next section.
- Press SEQ again on a tonal part to get a new random pattern in key.
- Per-sound delay, reverb, pan and kick pump (sidechain-style ducking).
- Eleven black-key performance effects, and MIDI clock in over USB and TRS.
- Every sound is synthesized. There are no samples.

[Play it in the browser](https://lazersnake21.github.io/hakke/emu/), no FM-1 needed. The full guide is in the [manual](docs/MANUAL.md), and every control is on the [cheat sheet](docs/CHEATSHEET.md).

## Install

1. Back up first. HAKKE keeps its songs in its own area of the flash and can't read projects saved by other firmwares.
2. Open [The Firmware Hub](https://thefirmwarehub.com/) or [HAKKE's own installer](https://lazersnake21.github.io/hakke/install/) in Chrome or Edge, connect the FM-1 with a USB data cable and press Install.
3. To leave HAKKE, install another firmware from the hub or press Back to official V15.

The package is also attached to each [release](../../releases) as `hakke-X.Y.fwsc`.

Identity: `FM-1_42553` plus the version digits (1.0 is `FM-1_42553010000`). It supports both FM-1 flash chips (`0x856014` and `0xB36014`).

## Building

HAKKE is an app for [fm1-base](https://github.com/charlesvestal/fm1-base). With fm1-base checked out:

```
python tools/build.py /path/to/hakke --release 1.0   # build/hakke-1.0.fwsc
python tools/build.py /path/to/hakke --host          # the simulator, for tests/
```

## Licence and credits

HAKKE is MPL-2.0 ([LICENSE](LICENSE)). Copyright 2026 Daniel Zeug. It's built on fm1-base by Charles Vestal (MPL-2.0) and felucca-bsp, from Felucca by Leo Kuroshita (Hügelton Instruments).

M-VAVE and FM-1 are trademarks of their owners. HAKKE is not affiliated with M-VAVE. You install it at your own risk.
