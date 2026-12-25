# demos

Larger programs that show off what X16 Logo can do, or work through an
idea at length: too long or too elaborate for the guide. Load one and
type the name its first lines give.

- `deckthehalls.lg`: "Deck the Halls" (the Welsh tune "Nos Galan"), the
  tune alone on one FM voice, ready to be arranged:
  `LOAD "demos/deckthehalls.lg`, then `DECK.HALLS`. Each of its five
  patterns is one line of the carol, and `:DECK.SONG` lists them in
  order.
- `holynight.lg`: Adolphe Adam's "O Holy Night" (1847, public domain)
  on the built-in tracker, with timpani: `LOAD "demos/holynight.lg`,
  then `HOLY.NIGHT`. It's longer than the 2 KB the patterns share, so a
  `WHEN [beat]` handler writes the chorus over the verse's patterns
  while the verse ends (guide chapter 54).
- `jinglebells.lg`: "Jingle Bells" (James Lord Pierpont, 1857, public
  domain), hand transcribed by Tim Patton, on BGPLAY:
  `LOAD "demos/jinglebells.lg`, then `JINGLE.BELLS`. It plays in the
  background, and SOUNDP says when it has ended.
- `sleigh.lg`: Santa's sleigh and two reindeer drifting across the
  night sky as sprites, Santa waving: `LOAD "demos/sleigh.lg`, then
  `SLEIGH`; any key ends it. Eight turtle shapes made with PUTSH (guide
  chapter 43), four turtles moving together by themselves with
  SETVELOCITY, and WHEN handlers that swap the reindeer's legs and
  Santa's arm.
- `snowflakes.lg`: by Tim Patton. Snowflakes of two kinds, in random
  places, sizes and colours, redrawn every 5 seconds while "Jingle
  Bells" and then "Deck the Halls" play: `LOAD "demos/snowflakes.lg`,
  then `SNOWFLAKE.DEMO`. It loads `jinglebells.lg` and
  `deckthehalls.lg` for you, and plays them in turn with
  `FOREACH :SONGLIST [RUN ?]`, waiting on SOUNDP for each to end.
- `snow.lg`: snow falling from the clouds on chapter 4's street at
  night, by palette cycling: `LOAD "demos/snow.lg`, then `SNOW`; any
  key ends it. About 170 flakes in three layers fall at once, yet each
  step changes only a few palette entries (guide chapter 40); a
  `WHEN [every 3]` handler moves them while the tracks are still being
  drawn: 10 one at a time, then the other 26 side by side, so snow soon
  falls across the whole sky. `SNOW.SINGLE` draws all 36 one at a time.
  Once all the snow is falling, Santa's sleigh from `sleigh.lg` drifts
  across above the houses, and "We Wish You a Merry Christmas" from
  `wewish.lg` plays over and over from when the houses are drawn; both
  files are loaded for you if they aren't already.
- `twinkle.lg`: the start of "Twinkle, Twinkle, Little Star" with
  TONE, one note to a procedure, as in guide chapter 7:
  `LOAD "demos/twinkle.lg`, then `TWINKLE`.
- `wewish.lg`: "We Wish You a Merry Christmas", the tune on one FM voice
  with a few drum accents (a kick, a tambourine, a snare into the chorus
  and a crash at the end): `LOAD "demos/wewish.lg`, then `WE.WISH`.
  REVIEW before release: this famous form of the tune may come from
  Arthur Warrell's 1935 arrangement, probably still under US copyright
  (see the file).

`make run` copies this folder to the emulator's SD card, as it does
`examples/` and `utils/`.
