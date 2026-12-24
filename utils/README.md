# utils

Small, self-contained procedures to copy into your own programs: the
sort of helper a program needs, but that would get in the way of the
guide's explanations. Each file says what its procedures do and how to
use them; `LOAD "utils/name.lg` brings one in.

- `retropalettes.lg`: colours 0-15 as on other old computers:
  `EGA.PALETTE`, `MSX.PALETTE`, `SPECTRUM.PALETTE`, `CPC.PALETTE`,
  `BBC.PALETTE`, `VIC20.PALETTE`, `INTELLIVISION.PALETTE`,
  `CGA.PALETTE` (its 4-colour palettes as four groups of four) and
  `MAC.PALETTE`, and `C64.PALETTE` to go back to the X16's own (which
  copy the C64's). `PALETTE.LOAD` sets your own 16 from `[r g b]`
  lists, 0-255.
- `palettefile.lg`: colours 0-15 to and from palette files for drawing
  programs (Pixelorama, Aseprite, GIMP): `PALETTE.SAVE "name.pal` (or
  `.gpl`) writes them as the X16 shows them, `PALETTE.READ "name.pal`
  reads the first 16 colours of a `.pal` or `.gpl` file. On a computer,
  `python3 tools/palettes.py export` writes every palette in
  `retropalettes.lg` as `.pal` and `.gpl` files (to `build/palettes/`),
  and `python3 tools/palettes.py import file.pal` prints a
  `NAME.PALETTE` procedure to add to `retropalettes.lg`.

`make run` copies this folder to the emulator's SD card, as it does
`examples/` and `demos/`.
