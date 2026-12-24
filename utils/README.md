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

`make run` copies this folder to the emulator's SD card, as it does
`examples/` and `demos/`.
