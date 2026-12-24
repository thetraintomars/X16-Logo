# demos

Larger programs that show off what X16 Logo can do, or work through an
idea at length: too long or too elaborate for the guide. Load one and
type the name its first lines give.

- `holynight.lg`: Adolphe Adam's "O Holy Night" (1847, public domain)
  on the built-in tracker, with timpani: `LOAD "demos/holynight.lg`,
  then `HOLY.NIGHT`. It's longer than the 2 KB the patterns share, so a
  `WHEN [beat]` handler writes the chorus over the verse's patterns
  while the verse ends (guide chapter 54).
- `twinkle.lg`: the start of "Twinkle, Twinkle, Little Star" with
  TONE, one note to a procedure, as in guide chapter 7:
  `LOAD "demos/twinkle.lg`, then `TWINKLE`.

`make run` copies this folder to the emulator's SD card, as it does
`examples/` and `utils/`.
