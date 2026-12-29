# Third-party material

Everything in this repository is our own work except what is listed
here (project rule: check the licence before using outside code or
data, and record it in this file).

| What | Where | From | Licence |
|---|---|---|---|
| VERA's default palette (256 12-bit colours), for the host build's dithering and `LOGO_SCREEN` pictures | `src/hal/host/hal_host.c` `hal_host_pal` | the X16 emulator, [X16Community/x16-emulator](https://github.com/X16Community/x16-emulator) `src/video.c` `default_palette` | 2-clause BSD, Copyright (c) 2019 Michael Steil, (c) 2020 Frank van den Hoef (checked 2026-12-16); the X16 build reads VERA's own palette |
| The `.CRT` cartridge file format (header layout and bank types), followed in `tools/make_cart.py`; no code copied | `tools/make_cart.py` | the X16 emulator, [X16Community/x16-emulator](https://github.com/X16Community/x16-emulator) `src/cartridge.h`, `src/cartridge.c` (r49) | 2-clause BSD, Copyright (c) 2023 Stephen Horn (checked 2026-12-16) |
| How the KERNAL boots a cartridge ("CX16" at $C000 in bank 32, entry at $C004, interrupts off), followed in our own boot code; no code copied | `src/hal/x16/cart/boot.s` | Commander X16 ROM, [X16Community/x16-rom](https://github.com/X16Community/x16-rom) `kernal/drivers/x16/x16.s` `boot_cartridge` (r49; an X16 addition to the KERNAL, not Commodore's code); the Programmer's Reference Guide, "Booting from Cartridges" | 2-clause BSD, per the ROM's `LICENSE.md` (checked 2026-12-16) |
| The WOPN bank format (header, bank names, 65- or 69-byte instruments, operators in register order), followed in `tools/fmpatches.py`; no code copied | `tools/fmpatches.py` | libOPNMIDI, [Wohlstand/libOPNMIDI](https://github.com/Wohlstand/libOPNMIDI) `src/wopn/wopn_file.c` (reader) and `src/opnmidi_opn2.cpp` (register order) | MIT, Copyright (c) 2018-2026 Vitaly Novichkov (checked 2026-12-25) |
| The ROM's FM patch format (26 bytes: $20, $38, then $40-$F8 for M1 M2 C1 C2) and `ym_loadpatch` loading one from RAM, used by SETINSTRUMENT's lists; no code copied | `x16-kit/fm/fmv_rom.S` (from Logo's `src/hal/x16/voicefm.s`), `tools/fmpatches.py` | Commander X16 ROM, [X16Community/x16-rom](https://github.com/X16Community/x16-rom) `audio/fm.s`, `audio/fmpatches.s` | 2-clause BSD, per the ROM's `LICENSE.md` (checked 2026-12-25); the ROM's flute (patch 73) is quoted as an example in docs/reference/13-sound.md and tests/fmpatch.lg |
| LABEL's 8x8 font: the X16's ISO-8859-15 character set ("ISO charset (PXLfont)") | `x16-kit/gfx/font_iso.inc`, made by `tools/make_label_font.py` from the emulator's `rom.bin` | Commander X16 ROM, [X16Community/x16-rom](https://github.com/X16Community/x16-rom) `charset/` | Public domain, per the ROM's `LICENSE.md` (checked 2026-12-11) |

The Forth 2012 test suite is used but not included: `forth/suite.sh`
(`make forth-suite`) downloads it from a fixed commit
(`4c87e5659c5b79bd7a6664daa56603df080c6f9b` of
[gerryjackson/forth2012-test-suite](https://github.com/gerryjackson/forth2012-test-suite),
now kept by Forth-Standard) into `tmp/`, which isn't committed. Its
licences, checked 2026-12-28: `tester.fr` and `core.fr` (John Hayes,
(C) 1995 Johns Hopkins University / Applied Physics Laboratory) "may be
distributed freely as long as this copyright notice remains", which
says nothing of changes; `coreexttest.fth` and `errorreport.fth` (Gerry
Jackson) are public domain, keeping the notice; `utilities.fth`,
`prelimtest.fth` and `coreplustest.fth` have no licence statement, and
the repository has no licence file. Tim's choice (2026-12-28): download
it at test time rather than keep copies.

No FM instrument banks are included. `tools/fmpatches.py` converts
banks people get themselves; each keeps its own licence, which the
script copies into the patch file with `--notice`. Banks checked
2026-12-25 and found free: fmmidi (3-clause BSD, Yoshio Uno),
DMXOPN2 (MIT), libOPNMIDI's `xg.wopn` (MIT); not free: banks taken
from games, Sega's GEMS instruments, NEC's and Fujitsu's drivers, Yamaha's
factory voices (for Tim's review), the Roland MT-32's ROMs. General
MIDI's instrument and drum names, which the script gives unnamed
instruments, are a standard's list, not anyone's creative work.

Programs from books (Harvey's *Computer Science Logo Style*, Hutton's
*Programming in Haskell*) were run from their own files to compare
behaviour and are not copied here; `examples/` holds our own versions
written from the descriptions.
