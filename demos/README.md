# demos

Larger programs that show off what X16 Logo can do, or work through an
idea at length: too long or too elaborate for the guide. Load one and
type the name its first lines give.

- `holynight.lg`: Adolphe Adam's "O Holy Night" (1847, public domain)
  on the built-in tracker, with timpani: `LOAD "demos/holynight.lg`,
  then `HOLY.NIGHT`. It's longer than the 2 KB the patterns share, so a
  `WHEN [beat]` handler writes the chorus over the verse's patterns
  while the verse ends (guide chapter 54).
- `snow.lg`: snow falling from the clouds on chapter 4's street at
  night, by palette cycling: `LOAD "demos/snow.lg`, then `SNOW`; any key ends it. About
  170 flakes in three layers fall at once, yet each step changes only a
  few palette entries (guide chapter 40); a `WHEN [every 3]` handler
  moves them while the tracks are still being drawn. `SNOW.ALT` draws
  10 tracks one at a time, then the other 26 side by side, a few rows
  of each in turn, so snow soon falls across the whole sky.
- `twinkle.lg`: the start of "Twinkle, Twinkle, Little Star" with
  TONE, one note to a procedure, as in guide chapter 7:
  `LOAD "demos/twinkle.lg`, then `TWINKLE`.

`make run` copies this folder to the emulator's SD card, as it does
`examples/` and `utils/`.
