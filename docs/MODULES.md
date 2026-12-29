# Parts of X16 Logo other X16 developers could reuse

A survey (2026-12-16) of what could be separated out into modules for
other Commander X16 projects. Extracted so far, into `x16-kit/` (one
folder per part, each with its own README, test and example; X16 Logo
builds from there): the float helpers, the emulator tools and the
banked-code kit (2026-12-27), bitmap graphics (2026-12-28).

The project is MIT-licensed, so all of it can be shared. Two borrowed
pieces carry their own notes, which must travel with them (see
THIRD_PARTY.md): the palette (BSD) and the label font (public domain,
from the X16 ROM). The Logo interpreter itself (evaluator, parser,
primitives) is too tied to Logo to be useful on its own; the
candidates are everything around it.

## Worth separating out, in rough order of value for effort

**1. Smaller float helpers for llvm-mos** (`x16-kit/float/`: done
2026-12-27)
- Exact replacements for llvm-mos's int → float conversions and float
  comparisons. They save 1.7–1.9 KB in any llvm-mos program that uses
  floats, on any 6502 machine (measured on the X16, C64 and Atari), and come with a test against the host's
  IEEE floats (8M conversions, 12M comparisons).
- Coupling: none; the file can be copied as is.
- Better still: offer it upstream, so everyone gets it. The helpers it
  replaces are LLVM's generic C (`compiler-rt/lib/builtins/floatsisf.c`,
  `floatunsisf.c`, `comparesf2.c`) built for the 6502 in the compiler's
  repository, llvm-mos/llvm-mos (the add, subtract, multiply and divide
  helpers there are already hand-written 6502 code); the SDK repository
  (llvm-mos/llvm-mos-sdk) only packages them. Both are Apache-2.0 with
  the LLVM exception, so contributing means offering the code under that
  licence; Tim decides, and the offer is his (no `gh` here).

**2. Emulator test and profiling tools** (`x16-kit/emutest/`: done
2026-12-27; `tools/emu_*.sh` are X16 Logo's settings for them)
- Golden tests: run a program in x16emu with input from a file, capture
  the output, compare with an expected file (`emu_logo_test.sh`).
- Real-speed benchmarks (`emu_bench.sh`).
- The profiler (`emu_profile.sh`): turns an `x16emu -trace` run into
  instruction counts per function and per source line. As far as we
  know nothing else does this for llvm-mos on the X16.
- Screenshots of the emulator screen (`emu_screenshot.sh`).
- Coupling: light. They assumed the `@@BEGIN@@`/`@@RAN@@`/`@@END@@`
  markers, a `TEST.LG` input file and the `build/x16test` path; the kit
  makes those settings, documents the markers, and has `emutest.h` (the
  markers and the stack measurement, for any llvm-mos program) and an
  example program with tests (`make kit-test`).

**3. Banked-code kit for llvm-mos** (`x16-kit/banks/`: done 2026-12-27)
- Running C from banked RAM at $A000:
  - the linker-script overlay pattern (`logo.ld`);
  - `pack_banks.py`, which writes the signed bank images;
  - the loader that checks those signatures (`hal_load_code`);
  - `bank.h`'s rules with the FAR wrappers;
  - `check_banks.py`, which reads the linked program and catches calls
    into the wrong bank, banked code writing the bank register, and the
    C stack running short.
- Why: the hardest problem in large X16 C programs; `check_banks.py` has
  caught real bugs here.
- Coupling: medium. The checker's ALLOWED list and Logo's other checks
  are now settings (`tools/banks_config.py`); `core/bank.h` takes the
  FAR macros and BSTR from the kit's `banks.h` and keeps Logo's bank
  numbers; `hal_load_code` calls the kit's `bank_read` and
  `bank_check`. The kit has an example with two banks, its linker
  script and a test, and `make kit-test` checks that the checker
  refuses a broken build.

**4. Cartridge kit** (`src/hal/x16/cart/boot.s`, `cart.ld`,
`tools/make_cart.py`, `src/hal/x16/cartrom.s`)
- Puts any PRG plus its code banks plus data files on a cartridge and
  boots it; writes both the raw `.BIN` and the emulator's `.CRT`; reads
  files from cartridge ROM with interrupts handled safely.
- Coupling: small. These become settings: the "LOGO" id, the patched
  symbol's name (`hal_code_source`), the first code bank, the library
  folder naming.
- Caveat: untested on real hardware. Wait for the physical card before
  publishing.

**5. Bitmap graphics, both modes** (`x16-kit/gfx/`: done 2026-12-28,
with item 6's fill helpers; Tim chose proper modules over copying)
- 320×240 in 256 colours and 640×480 in 4 with Bayer dithering, plot,
  line, XOR, clear, checksum, and the helpers a flood fill needs; one
  implementation for the X16 and a PC, through five I/O routines
  (`gfx_io.h`). Each program places its parts in banks with its own
  `gfx_config.h` (Logo's: `src/gfx_config.h`, the same banks as
  before). Logo builds from it with every test, bank size and benchmark
  as before; its own test draws four pictures on the PC and in x16emu
  and requires the same checksums.
- The X16 community has little 640×480 bitmap code, so this fills a gap.

**6. Fast flood fill and polygon fill** (x16-kit/gfx: the flood fill
`gfx_flood` since turtle step 4, and LABEL's text `gfx_text` and
FILLED's polygon fill `gfx_poly` since 2026-12-29, their stores hooks;
X16 Forth's LABEL and FILLED use them: done)
- A row-at-a-time flood fill reading rows through VERA's auto-increment
  and auto-decrement (`gfx_scan`, 4.6× faster than pixel reads); an
  even-odd polygon fill; LABEL's run-length text drawing.
- Coupling: medium. Pending work is kept on Logo's evaluator stack and
  heap (`spush`, `cons`); it would need a small stack interface passed
  in.

## Useful, but more tied in

**7. Sound helpers and the 60 Hz dispatcher** (Tim, 2026-12-28: three
folders, x16-kit/vsync, x16-kit/psg, x16-kit/fm, PSG first; songs and
the drum kit stay in Logo for now. The plan: x16-kit/sound/README.md.
x16-kit/vsync: done 2026-12-28; x16-kit/psg and x16-kit/fm, step 1 of
each (tones and BGTONE's queue; the ROM bridge, PLAY's string and
BGPLAY's queue): done 2026-12-28. Step 2, both kinds of voice together
(Tim, 2026-12-28: one split of voiceirq.s, not two): done 2026-12-28.
Songs and drums: x16-kit/song, a fourth folder (Tim, 2026-12-28: games
in Forth want them), done 2026-12-28; Logo's notation stays Logo's)
- The dispatcher (`vsync.s`, Step 9c): one handler chained in front of
  the KERNAL's, running background tasks on VSYNC from one code bank;
  each task in its own file with a reset and a tick routine, and the
  rules for tasks (cycle budget, registers, VERA save/restore) in its
  header. Tasks so far: the PSG queue (`sndirq.s`) and mouse sampling
  (`mouseirq.s`).
- FM through the ROM's audio bank (`fm.s`), saving the zero-page
  registers the ROM would otherwise overwrite.
- Coupling: tied to code bank 11 and fixed golden-RAM addresses
  (memmap.h); the task list is a few `jsr`s in `vs_tick`.

**7b. The mouse and joysticks** (`x16-kit/input/`; Tim, 2026-12-28:
next after sound, before the turtle, as games want it; done 2026-12-28)
- The mouse sampled once a frame by a 60 Hz task (Logo's `mouseirq.s`),
  so a quick press between two looks isn't lost: its position, the
  buttons held, the last press and where; and the joysticks (the
  KERNAL's JOYSTICK_GET, made active-high). A PC stand-in the program
  sets, for its tests.
- X16 Logo builds from it (MOUSEPOS CLICKPOS BUTTONP BUTTON JOYSTICK, as
  now); X16 Forth gets the same words. WHEN [click]'s count stays
  readable for the turtle module's events later.

**9b. Sprites** (`x16-kit/sprite/`; Tim, 2026-12-29: a full sprite
module, with motion now: the plan in its README. Step 1, the sprite
layer under x16-kit/turtle's sprites, step 2, collisions, and step 3,
motion (Logo's moving turtles on the kit's task), and step 4, X16
Forth's sprite words: done 2026-12-29)

**8. Full-screen text editor** (`x16-kit/edit/`; Tim, 2026-12-29:
Logo's editor as the module, and X16 Forth's EDIT on it: done)
- An 80×60 nano-style editor on a gap buffer, about 600 lines.
- Coupling: medium; needs a screen interface (the `ed_*` routines) and
  loses its bank attributes.

**9. Turtle engine** (`x16-kit/turtle/`; Tim, 2026-12-28: the engine,
then the sprite, then Forth's words, FILL after, motion later. Step 1,
the engine and its lines: done 2026-12-28; step 2, the sprites and
several turtles' states, step 3, Forth's words, and step 4, FILL (in
x16-kit/gfx): done 2026-12-29; motion later)
- Fixed-point turtle maths, an exact sine table, WRAP/WINDOW/FENCE
  edges, line drawing that matches the host build.
- Written to be language-neutral (a Forth or BASIC extension could use
  it); only FILLED's point list touches Logo's heap.

**10. Text console over the bitmap** (`x16-kit/console/`, 2026-12-29:
Logo's console as the module, with 80 x 60 text; X16 Forth's prompt on
it: done)
- Split and full screen, a line editor with history, the MORE pager, the
  cursor window.
- Coupling: medium; written against hal.h's names.

**11. Small, easy pieces** (the DOS helpers are x16-kit/dos since
2026-12-29, with X16 Forth's DIR FILES DIRS CD DOS")
- `make_sprites.py`: pre-rotated sprite images, 4 bpp, 36 headings (its
  output is x16-kit/turtle's `sprites/` since 2026-12-29).
- `make_label_font.py`: pulls the 8×8 ISO font out of `rom.bin`.
- `spr_set`: sprite addressing in 32-byte units.
- DOS helpers (`dos.h`, `dir.c`): drive status, the directory listing
  parser, the host-filesystem `CD` workaround, the `CIOUT` trick that
  keeps file output out of `-echo` logs.

**12. Banked-RAM heap with garbage collection** (`heap.c`, `raw_x16.s`)
- Nodes stored by byte plane, 16-bit handles, mark-and-sweep without
  recursion. Valuable to anyone writing a Lisp or Scheme for the X16.
- Coupling: high (Logo's object tags). The hardest to separate.

## How to package it

- One folder first: `x16-kit/` in this repo (or a sibling repo), one
  subfolder and README per module. The project keeps using its own
  copies so nothing gets out of step.
- Order: float.c (as an llvm-mos contribution); the test and profiling
  tools; the banking kit and checker; the cartridge kit (after the card
  confirms it); hires and fill.
- Effort: 1–2 a session or two; 3–4 each need an example program; 5–12
  need API design, so later.
- Costs: published modules become an API that's harder to change; each
  needs an example and a test; the project slows while extracting; the
  banking and cartridge kits assume llvm-mos, so cc65 users get only the
  ideas.

## Interaction with Step 9 (games)

- Unaffected, extract any time: float, the tools, cartridge, hires,
  fill, editor, DOS helpers.
- Affected: Step 9 puts sprite motion and `WHEN` event flags into the
  VSYNC interrupt (with sound and mouse already there), and speeds up
  procedure calls and variable lookup in the evaluator and heap. Build
  the interrupt as a small dispatcher with separate sound, mouse and
  sprite tasks from the start, so it stays separable (module 7 and the
  new sprite mover). Leave module 12 until those speed-ups settle.
- New candidates Step 9 creates: the IRQ sprite mover, the tile-layer
  commands, and the event-flag mechanism. Give them their own files and
  a HAL-style interface as they are written.
