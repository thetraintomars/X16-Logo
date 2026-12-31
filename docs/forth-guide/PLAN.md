# Plan for the Forth guide (2026-12-30, the outline agreed with Tim;
all 18 chapters written, first draft; chapter 18, fixed point, added
2026-12-31, and Forth and Logo moved to 19)

*Learning X16 Forth*: a beginner's guide to FORTH.PRG, the Forth for
the Commander X16. Tim (2026-12-30): a guide for Forth itself first, so
people can get familiar with the syntax, before the Logo guide's
chapter on moving a slow Logo procedure into Forth; it teaches
FORTH.PRG, lives on its own (docs/forth-guide/), and stands alone (no
Logo needed). This file records the plan; it isn't part of the guide
(tools/check_forth_guide.py reads only NN-*.md).

## Ground rules

- The Logo guide's (docs/guide/PLAN.md): older kids up to adults with
  no programming background; plain language and short steps, not
  childish; the text is new.
- Every example is real: each ```forth block runs in FORTH.PRG in
  x16emu (tools/check_forth_guide.py; the test build reads TEST.IN), and
  its ```text block is what it prints. Pictures and the
  examples/forth-guide files are made from the chapters (--write).
- Forth's own ideas taught as such, not as Logo with the order turned
  round: the stack first, then words that use it; stack comments
  ( before -- after ) from the first definition on.
- Where X16 Forth differs from other Forths (Logo's names for the X16
  words, FAST, far memory, the editor), say so, so a reader can use
  books and the Forth 2012 standard later.
- Each chapter ends with things to try.

## The outline (Tim, 2026-12-30)

Tim on the first draft: "focus part one on the basics of Forth
exclusive of the extra Logo-like features we added, such as the
turtle. Memory and arrays, text, debugging should be in part 1.
Pictures and the turtle can move to part 2. How Forth works and speed
and memory should come earlier." So part 1 is Forth as any Forth has
it (the Forth 2012 words), with only what it needs of X16 Forth's own
(EDIT to keep your words, FAST in chapter 11); part 2 is the X16.

## Part 1: The language

| # | Chapter | Main ideas | Example programs |
|---|---|---|---|
| 1 | First steps | starting FORTH.PRG, the `ok` prompt, numbers and `.`, arithmetic written after its numbers, `.S`, `CR`, `."`, mistakes and what Forth says | a calculator session |
| 2 | The stack | DUP DROP SWAP OVER ROT NIP TUCK 2DUP 2DROP; stack diagrams; why Forth keeps numbers there | squaring, averages, a few puzzles |
| 3 | Your own words | `:` and `;`, comments `\` and `( )`, stack comments, words using words, redefining, `WORDS`, `MARKER`, keeping words: `EDIT` and `INCLUDE` | greetings, unit conversions |
| 4 | Choosing | comparisons, flags (true is -1), `IF ELSE THEN`, `AND OR INVERT`, `ABS MIN MAX NEGATE` | a grade, the larger of two, even or odd |
| 5 | Repeating | `DO LOOP` and `I`, `+LOOP`, `BEGIN UNTIL`, `BEGIN WHILE REPEAT`, `AGAIN`, `LEAVE`, `EXIT`; the STOP key | times tables, countdowns, counting digits |
| 6 | Variables and constants | `VARIABLE @ ! +! ?`, `CONSTANT`, `VALUE TO`, when to use the stack instead | a score, a counter, settings |
| 7 | Memory and arrays | addresses, `CREATE ALLOT , C, CELLS CELL+`, `C@ C!`, tables and arrays, `FILL ERASE MOVE`, `HERE UNUSED`; data space | a list of scores, a lookup table, a histogram |
| 8 | Text | characters and `EMIT CHAR [CHAR]`, strings as address and length, `S" TYPE`, `ACCEPT`, comparing and copying strings, number formatting `<# # #S #>`, `BASE HEX DECIMAL` | a name greeter, a times table in columns, hex and binary |
| 9 | When things go wrong | Forth's messages, the stack after a mistake, testing a word at a time with `.S`, `DEPTH`, `CATCH THROW ABORT"`, the STOP key again (FORTH.PRG has no `SEE`) | finding and fixing bugs in small words |
| 10 | How Forth works | the dictionary, interpreting and compiling, `STATE`, `IMMEDIATE`, `POSTPONE`, `'` and `EXECUTE`, `DEFER IS`, defining words with `CREATE DOES>`, `RECURSE` | a counter maker, a tiny menu of words |
| 11 | Speed and memory | how fast words are (measuring with the clock), why the stack is fast, `FAST` (X16 Forth's fast area), data space and far memory (`FAR-BUFFER:`, `FAR@ FAR!`), the room left | timing a loop, a big table in far memory |

## Part 2: The X16

| # | Chapter | Main ideas |
|---|---|---|
| 12 | Pictures | `LORES HIRES`, `SETPIXEL PIXEL LINE FILLRECT FILLPOLY FILLAT`, colours and the palette, `CLEAN`, the screens (`TEXTSCREEN SPLITSCREEN FULLSCREEN`) |
| 13 | The turtle | `FORWARD RIGHT PENUP SETPC SETXY ...` (Logo's names), recursion drawing: polygons, spirals, a tree |
| 14 | Sound and music | `TONE NOTE PLAY BGPLAY`, the voices, songs and drums |
| 15 | Keys, joysticks and the mouse | `KEY? KEY JOYSTICK MOUSEPOS BUTTON`, `MS`, a game loop |
| 16 | Sprites and moving turtles | the sprite words, moving turtles and trails |
| 17 | Files and the SD card | `DIR FILES DIRS`, `INCLUDE`, the file words (`OPEN-FILE READ-LINE WRITE-LINE ...`), `DOS` |
| 18 | Fractions with whole numbers | fixed point (Tim, 2026-12-31: the basics, scaling and input, simple examples and harder ones): scales and `*/`, rounding, typing fractions in, choosing a scale, 4.12 with `M*` and shifts, a thrown ball, a sine table, a 3D cube (the Logo guide's chapter 45), a fractal fern with zooming; the Mandelbrot set as an exercise |
| 19 | Forth and Logo | Logo with Forth inside (FORTHLOAD, FORTHDEFINE): what each is good at, fractions across with FX and UNFX; the Logo guide's chapter on moving slow Logo into Forth takes it from there |

## Tooling

- tools/check_forth_guide.py (2026-12-30): the chapters' ```forth
  blocks in one FORTH.PRG session each (x16emu, build/forthguide);
  `norun`, `error`, `file=NAME` (a file on the card, for INCLUDE),
  ```text output, `<!-- input: -->` lines (ACCEPT), `<!-- picture: -->`
  (the emulator's screen). FORTH.PRG's test build marks an error with an
  @@error@@ line (fmain.c), which emutest.sh's tests leave out.
- The web copy is on GitHub Pages (https://thetraintomars.github.io/X16-Logo/forth/), with the Logo
  guide's (tools/make_guide_page.py, .github/workflows/pages.yml).
