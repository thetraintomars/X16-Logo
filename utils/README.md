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
- `palettefile.lg`: the whole palette to and from palette files for
  drawing programs (Pixelorama, Aseprite, GIMP), so colours and colour
  cycling can be designed there: `PALETTE.SAVE "name.pal` (or `.gpl`)
  writes all 256 colours as the X16 shows them (`(PALETTE.SAVE
  "name.pal 16)` only 0-15), `PALETTE.READ "name.pal` sets colours 0, 1,
  2 ... from a `.pal` or `.gpl` file, up to 256. On the X16 all 256 take
  about 4 seconds to save and 6 to read. On a computer, `python3
  tools/palettes.py export` writes every palette in `retropalettes.lg`
  as `.pal` and `.gpl` files (to `build/palettes/`; `--full` adds the
  X16's own colours 16-255, for all 256), and `python3
  tools/palettes.py import file.pal` prints a `NAME.PALETTE` procedure,
  up to 256 colours, to add to `retropalettes.lg`.

`make run` copies this folder to the emulator's SD card, as it does
`examples/` and `demos/`.
