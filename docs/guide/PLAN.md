# Plan for the guide (agreed with Tim, 2026-12-19/20)

The beginner's guide, *Learning X16 Logo*, grows into seven parts plus a
companion reference. This file records the whole plan, so later work
follows it. It is not part of the guide itself (tools/check_guide.py
and tools/make_guide_page.py read only README.md and NN-*.md).

## Ground rules (all parts)

- Audience: older kids up to adults with no programming background.
  Plain language and short steps, not childish.
- The text is new. Older manuals (C64 Logo, the KWWC Commodore Logo
  book, TRS-80 Color Logo, in /Volumes/Travel SSD/ebooks/Lisp/Logo) give
  the order of topics only; the TRS-80 manual forbids reproducing any
  part of it. Other books Tim has (Hutton, Real World Haskell, Lisp from
  Nothing, Practical Common Lisp, SICP, How to Design Programs, CSLS,
  Thinking Like a Computer Scientist) give ideas, not text.
- Every example is real: each ```logo block runs in the checker
  (`make test`). Pictures and examples/guide files are made from the
  chapters (`tools/check_guide.py --write`).
- **Examples for nearly every command that takes complex input**, used
  in practical ways, not only defined (Tim: UCBLogo's manual gives no
  worked examples for CASE, COND, the functional-programming
  procedures and similar). The guide uses them in programs; the
  reference (below) gives each one its own small examples.
- The web copy is on GitHub Pages (https://thetraintomars.github.io/X16-Logo/logo/), with the Forth
  guide's: .github/workflows/pages.yml runs tools/make_guide_page.py on
  each push to main that changes a guide.

## Part 1: Pictures and sound (written, first draft)

Chapters 1-11: first steps, the turtle, REPEAT, procedures, inputs,
colour, sound and music, coordinates, chance, recursion, many turtles.

## Part 2: Words, lists and programs that talk back

What every later part needs; testing and functional programming moved
out (parts 3 and 4).

| # | Chapter | Main ideas | Example programs |
|---|---|---|---|
| 12 | Boxes with names | MAKE, THING, `:name`, LOCAL; values that change while a program runs | a score counter; a turtle that remembers how far it walked |
| 13 | Words | WORD, FIRST, LAST, BUTFIRST, BUTLAST, COUNT, ITEM, UPPERCASE | plurals, initials, secret codes |
| 14 | Lists | sentences as lists; SENTENCE, LIST, FPUT, LPUT, MEMBERP, PICK | a shopping list, a random sentence maker |
| 15 | Procedures that answer | OUTPUT; commands compared with operations; yes/no procedures (predicates) | double, average, vowelp, area |
| 16 | Recursion with words and lists | deal with the first item, then the rest; counting, reversing, keeping some items | count the vowels, reverse a word, pig Latin |
| 17 | Choosing what to do | IF and IFELSE again, then CASE and COND used for real | a menu, grading a mark, a tiny calculator |
| 18 | Talking to the user | READLIST, READWORD, answers and IFELSE, RUN | a quiz, a fill-in-the-blanks story, guess the number |
| 19 | Keys and the mouse | READCHAR, KEYP, WHEN [key], WHEN [click], MOUSEPOS | a drawing program steered by keys, then by the mouse (after the C64 manual's QUICKDRAW idea) |
| 20 | Keeping things | arrays, property lists, writing and reading files | a high-score table on disk, a small phone book |

FOREACH appears once in part 2, as "do this for each item", without the
theory (that's part 4).

## Part 3: Finding and fixing mistakes

1. Reading error messages: the common ones, what they mean, where they
   point.
2. Testing: write the expected answers first (How to Design Programs);
   a `check` procedure; a test file to LOAD after every change.
3. Common bugs, explained once: `random 2 = 0`, `:n -1`, a missing stop
   rule, a procedure that doesn't tidy up, OUTPUT compared with PRINT.
4. Looking inside: printing values, then TRACE on a recursive procedure.
5. Step by step: STEP, PAUSE and CONTINUE; looking at variables in the
   middle of a procedure.
6. When it goes wrong: ERRACT set to `[pause]`; CATCH, THROW and ERROR
   so a program handles its own errors.
7. Case studies: a broken tree, a quiz that scores wrongly, a game loop
   that freezes; each found and fixed with the tools above.
8. Is it fast enough? TIMEIT, and comparing two ways of doing a thing.

## Part 4: Advanced programming (written, first draft: chapters 29-38)

**Control flow in depth:** WHILE, UNTIL, DO.WHILE, DO.UNTIL, FOR,
FOREACH; CASE and COND in full (several matches per clause, ELSE,
OUTPUT and STOP inside them); RUN and RUNRESULT; CATCH and THROW as an
early way out; TAG and GOTO, honestly described. Project: a
menu-driven program (a unit converter or a quiz manager).

**Functional programming, built up step by step** (ideas from SICP,
Hutton, How to Design Programs):

1. Procedures as data: APPLY, INVOKE, templates (`?`, `?1`, `[[x] ...]`).
2. MAP, FILTER, FIND, each beside the recursive version from part 2.
3. REDUCE and CASCADE: folding a list into one answer; repeating a step.
4. Writing higher-order procedures: compose, twice, count.if.
5. Data structures: stacks and queues (PUSH, POP, QUEUE, DEQUEUE),
   trees as nested lists, property lists as records.
6. Macros and backquote: writing control structures (while, unless).
7. Project: a calculator that reads expressions like `3 + 4 * 2`, a
   small parser and evaluator.

Files at an advanced level (records, random access) belong here: see
the milestone below.

## Part 5: Advanced graphics (written, first draft: chapters 39-46)

1. 640x480: HIRES, choosing the 4 colours, dithering, 80-column text,
   when to use which mode (few good examples exist for the X16).
2. The palette: SETPALETTE for colour cycling (animated water and fire
   without redrawing), fades.
3. Pen modes: PENREVERSE (XOR) to draw and undraw for animation;
   rubber-band lines.
4. Pixels: SETPIXEL, LINE, FILLAT, PIXEL; function plots, a Mandelbrot
   set, reading the screen back.
5. Turtle shapes: PUTSH, SETSH, a shape per heading, ATARI.SHAPE.
6. Tiles in depth: DEFTILE, pictures and maps from tiles, tile
   collisions.
7. Geometry: SCRUNCH; 3D wireframes projected on the screen; rotation.
8. Animation: erase and redraw, moving turtles, WHEN [every] timing,
   sound in time with pictures.

## Part 6: Advanced sound

Written 2026-12-23 as chapters 47-54 (the sound engine's stages 1 and
2). Chapter 54 is a soundtrack for a small game, since part 7 isn't
written yet, and shows the planned MIDI commands under a "not built
yet" box; ZSM is mentioned as coming after the first release.

1. What a sound is made of: waveforms, volume, envelopes (attack,
   decay, sustain, release), panning.
2. Several voices: chords, a melody over a bass line, both chips at
   once.
3. Rhythm and drums: PSG noise, the FM drum instruments (128-162).
4. A tracker in Logo itself: a small one from lists and WHEN [every n],
   to show patterns, rows and tempo (uses part 4's data structures and
   higher-order procedures).
5. The built-in tracker: the same ideas played by the native player,
   steady even when the program is busy.
6. Music that changes: sections, loops, transitions, layers added and
   removed as a game gets tense.
7. Sound effects with music: keeping voices free for effects,
   priorities.
8. A soundtrack for one of part 8's games; playing ZSM music files.

## Part 7: Faster with Forth (written 2026-12-30, first draft)

Chapter 55 (Tim: its own part, after part 6, so the chapters before
it run in ordinary Logo): for Logo with Forth inside (`<!-- build:
forth -->`, below). Just enough Forth for a reader of this guide (the
stack, `:` `;`, a table of the words used against Logo's), FORTH,
FORTHDEFINE, FORTHLOAD, FORTHCALL; chapter 42's chaos game moved into
Forth (CHAOS.FS, its own RANDOM; 10.07 s for 1,000 dots in Logo, 0.4 s
in Forth), Logo setting the corners with the turtle (CORNER); what
crosses (whole numbers, a list for several), Forth's errors caught by
CATCH; which language for what, and the way to work. The Forth guide
(docs/forth-guide/) teaches the language; its chapter 18 is the same
meeting from Forth's side, with the falling sand.

## Part 8: Game programming

One chapter per common kind of game, each a complete small game
introducing one technique, building on parts 1-6:

| Game type | Example | Technique |
|---|---|---|
| Turn-based board game | noughts and crosses | board as an array, rule-based computer player |
| Puzzle with the mouse | memory cards or a sliding puzzle | clicks on a grid, shuffling |
| Real-time arcade on tiles | worm or snake | game loop with WHEN [every], queues |
| Physics and two players | space duel | velocity, gravity, joysticks |
| Maze or platform | collect the gems | tile collisions, levels from data |
| Text adventure | explore a house | property lists, a word parser |
| Shooter with sprites | dodge and shoot | many turtles, TOUCHING, LEAD |
| Finishing touches | | title screen, sound effects and music, a high-score file, making it fast enough on the X16 |

examples/noughts.lg, worm.lg and duel.lg become the finished versions
to compare against.

## Companion: Logo by example (reference)

Every command, grouped like the README's tables (control, templates,
higher-order, words and lists, graphics, sound, files...). Each entry:
one line on what it does, two or three small examples with their exact
output, and links to where the guide uses it in a real program. Every
example is run and its output checked. Built alongside the guide: each
part adds the entries for the commands it introduces. CASE, COND, MAP,
FILTER, REDUCE, CASCADE, APPLY, FOREACH and the other commands with
complex inputs get full sets of examples. (Tim compared UCBLogo's
manual unfavourably with Hoogle.)

## Tooling the later parts need

- **Check printed output:** when a ```text block follows a ```logo
  block, compare Logo's real output with it (parts 2-4 and the
  reference are mostly text).
- **Scripted keyboard input**, so quizzes, menus and games can be run
  by the checker (otherwise they stay `norun`).
- **640x480 pictures:** the host's LOGO_SCREEN saves only the 320x240
  screen; part 5 needs the hires screen saved too.
- **Chapters with Forth** (done 2026-12-30). Tim: "Make Forth either
  part of the standard build or a separate one with both and use that
  in the future to test the examples." A separate build: Logo with
  Forth inside (make LOGO_FORTH=1), as making it standard would cost
  every Logo about 3 KB of resident RAM (C stack room 4,510 -> 1,354)
  and seven banks. Forth's core is 65C02 code, so no host build can run
  it: a chapter with `<!-- build: forth -->` runs in x16emu on the
  LOGO_FORTH=1 test build (tools/check_guide.py), its ```forth
  file=NAME blocks put on the card for FORTHLOAD (and copied to
  examples/guide/), its pictures the emulator's whole screen.

## Milestone: advanced file access (before part 4) — done 2026-12-20

Finish the remaining file commands before part 4 is written, since
records and random access belong there: OPENUPDATE, READPOS,
SETREADPOS, WRITEPOS, SETWRITEPOS (UCBLogo's; NEXT.md "group 2"), and
check binary-safe reading (every byte 0-255, including 0), which ZSM
loading also needs. Part 2 chapter 20 uses only OPENREAD, OPENWRITE,
READLIST and friends, which exist.

## Milestone: the sound engine (before part 6)

Design first, agreed with Tim, then build while parts 2-5 are written.
What X16 Logo lacks today: several voices at once (TONE is one blocking
PSG voice, BGTONE one background voice, PLAY waits for the ROM's FM
player), PSG waveforms, volume, envelopes, panning, background FM
music, patterns, looping, transitions, muting, tempo changes, fades, and
a way for programs to follow the music.

Proposed shape (a sketch to design properly):
- Voice setup (waveform, volume, pan, envelope) for PSG voices.
- PATTERN "name [...] from Logo lists; SONG [intro verse chorus];
  PLAYSONG and STOPSONG play in the background from the 60 Hz interrupt.
- LOOPSONG, NEXTSECTION, MUTE n, UNMUTE n, SETTEMPO, FADE for game music
  (layering: quiet and busy versions of the same patterns).
- WHEN [beat ...] or WHEN [row ...] to run game code in time with music.
- **ZSM playback** (Tim: try for it; anything that brings in more users).
  ZSM is the X16 community's music format; Furnace exports it. Check
  the format and existing players (and their licences) first.

**Keep it portable** (Tim: someone may port to a C64 Ultimate with
stereo SID, or an Amiga with MOD files). Split it so:
- the pattern and song engine, the Logo commands and their timing are
  portable code (src/services, src/prims) that drive abstract voices;
- the voices themselves (how many, waveforms, volume, pan, envelope,
  note on and off) are a hal.h interface each platform implements
  (PSG and YM2151 here; SID or Paula elsewhere);
- file-format players are optional per-platform modules: ZSM on the
  X16 (its data is YM2151 and VERA PSG register writes), MOD or SID
  formats on other machines. docs/PORTING.md gets the voice interface
  when it exists.

## Bonus project: drawing SVG files (outside the main sequence)

Tim, 2026-12-20: a bonus project, not one of the numbered parts. A
converter from SVG to Logo drawing instructions, in two versions:

- **tools/svg2logo.py** (Python): paths, lines, polygons, polylines,
  rectangles, circles and transforms; curves flattened to short lines;
  scaled to 640x480; stroke colours mapped to the 4 hires colours.
  Writes a .lg file of `pu setxy ... pd setxy ...`. It also makes the
  sample 640x480 pictures for part 5 (own or CC0 artwork only). Shipped
  with the project for readers to compare with, or to use as a template
  on a more powerful machine.
- **The same in X16 Logo:** read with READCHAR (path data is longer
  than a 255-character word), drawing as it reads. A tokenizer like
  chapter 38's (numbers without spaces, repeated commands), curves
  split recursively, transforms with MAP and templates, one-character
  lookahead with a variable and with SETREADPOS. A subset only: no
  arcs, CSS, gradients, text or fills. Macros left out (they don't fit
  naturally). Slow on the X16, which links back to chapter 28.
  Possibly two chapters: (1) the file, tags, attributes, polygons and
  polylines; (2) paths, curves and transforms.

Lines and circles end as pixels on the screen; the .lg file keeps them
as instructions, so a picture can be scaled before drawing. Circles are
drawn as many short lines.

## Milestone: the audit (after the sound engine and part 6)

Tim, 2026-12-20: once the sound system is expanded and the advanced
sound part is written, audit the code, the docs and the comments
(stale comments, docs that no longer match the code, dead code).

## Milestone: code shrinking and cartridge packaging (later)

Tim, 2026-12-20: discuss ways to get the code in memory below 256 KB if
possible, not counting the editor. This comes with planning the
cartridge packaging. The open pull request on the GitHub repository is
to be discussed at the same time.

**Decisions (Tim, 2026-12-20):**
1. ZSM through **ZSMKit** if its licence and memory layout allow, to
   be part of the wider X16 community. Check both before building.
2. **PSG first**; FM voices (NOTE and patterns on YM2151 channels with
   ROM patches) are a second step.
3. Pitch as **both** note names (`c4`, sharps `c+4` as in PLAY) and Hz.
4. Patterns written as **Logo lists**, not PLAY-style strings: no
   markup language inside Logo unless it is really better.
5. A **22nd code bank** is fine (minimum 312 KB). Later the footprint
   may shrink: the code-shrinking milestone, the open PR, or parts of
   the language that can be unloaded.

**ZSMKit check (2026-12-20,** github.com/mooinglemur/zsmkit, v3, last
commit 2025-12-15): it fits.
- **Licence:** MIT, so it can ship with us; its copyright notice goes
  alongside the binary (e.g. in LOGOLIB or the README's credits).
- **Form:** a prebuilt `zsmkit-a000.bin`, loaded at $A000 into two
  adjacent RAM banks, with a jump table at $A000. Built with cc65, so
  we ship the binary and need no change to our llvm-mos build. Its
  llvm-mos demo is still for v1 (code at $8C00); we call the v3 jump
  table through our own banked trampoline instead.
- **Memory:** two banks of its own (so 312 KB becomes about 320-328 KB
  minimum, counting our 22nd), plus a 256-byte low-RAM work area that
  we choose (it uses about 219 bytes). Golden RAM is mostly taken, so
  finding that 256 bytes is part of stage 3. Zero page: only $02-$03,
  saved and restored.
- **Interrupt:** `zsm_tick` is safe to call from an IRQ, once per
  frame. We call it from our 60 Hz dispatcher (vsync.s) with its bank
  mapped, rather than using its own `zsmkit_setisr`. Its callbacks run
  inside the tick: no KERNAL calls, no screen updates, so they only set
  a flag that WHEN reads.
- **Sharing the chips:** 8 priority slots (0-3 FM and PSG, 4-7 PSG and
  PCM only); a higher slot borrows channels and gives them back. For
  our own voices, `zsm_psg_suspend` / `zsm_opm_suspend` hand a channel
  to Logo. Per-channel and overall attenuation, loop on/off, tempo
  (`zsm_setrate`), sync and loop callbacks exist; a fade would be ours
  (stepping `zsm_setatten`). Songs live in banked RAM that we load
  (no streaming from disk in v3). ZCM samples come along for free.
- **ROM:** R44 or later; we already need R48 for file positions.
- **Not yet read:** `src/zsmkit.inc` and the rest of the source, for
  the exact registers each call uses and its full zero-page use. Do
  that at the start of stage 3.

BGPLAY (2026-12-21) is in: PLAY's notation queued for FM channel 1 and
played by fm_task in the 60 Hz dispatcher; its key-code table, queue and
note on/off writes are the start of stage 1's FM voice layer.

**MIDI (Tim, 2026-12-23).** Tim is getting the official X16 UART card
(TI TL16C2550 dual UART, serial and MIDI, a header for a wavetable
board; no wavetable board ordered). Decisions:
1. Keep room for MIDI in and out in the engine from the start; build
   the MIDI part when the card arrives (IO address and IRQ line to be
   found from the card, $9F60-$9FDF).
2. MIDI channels are a third kind of voice beside PSG and FM, so
   patterns and songs can play out to MIDI.
3. A larger set of simple commands, aimed at non-experts, rather than
   one MIDI command with a list: MIDINOTE channel note velocity,
   MIDIOFF channel note, MIDIPROGRAM channel n, MIDICC channel
   controller value, MIDISEND [bytes], MIDIP, MIDIREAD (the next
   message as a list, e.g. [note 1 60 100]), WHEN [midi] [...].
4. Input needs the card's interrupt (31250 baud is about 52 bytes a
   frame; the UART's FIFO holds 16): a check at the start of our IRQ
   handler, a 256-byte receive ring and a small send queue, in resident
   RAM (the intern fix of 2026-12-23 left ~900 bytes of C stack spare).
   The host build logs MIDI as it logs sound, for tests.
5. No General MIDI names for now (no wavetable board); can come later.

Build stages: (1) voice HAL and envelopes, VOICE, ENVELOPE, NOTE, a host
sound log for tests; (2) patterns, songs, tempo, MUTE, FADE, WHEN
[beat]; (3) ZSM, deferred until after the first public release (Tim,
2026-12-23); (4) part 6.

**LFO decisions (Tim, 2026-12-23):** only what the hardware does, so
vibrato and tremolo are FM-only (the YM2151's LFO; VERA's PSG has
none); SETWOBBLE speed (wave), SETVIBRATO voice 0-7, SETTREMOLO voice
0-3; the overall depths fixed until users ask for more, and
SETWOBBLE's name kept until people want a more technical one (then an
alias). Free FM patch sets (MT-32, SEGA) come with
FM, licences checked first.

**Drum kit decisions (Tim, 2026-12-23):** (1) the ROM's FM drums,
which suit a wavetable card later: loaded onto their own free FM voices
when there are enough, swapped by the interrupt when there aren't (no
separate interrupt is needed: the clash is the ROM's state, not time);
(2) human-readable names for a core set, drumNN (the General MIDI
number) for the rest; SETDRUM moves a drum to another voice, such as a
PSG hi-hat (SETDRUM is the name people will expect); (3) several hits
in a step; (4) a pattern marks its kit track with `kit` in place of a
voice (most users will make drum parts with an interface, not by hand).

**Stage 2 decisions (Tim, 2026-12-23):** a pattern step is a quarter of
a beat; NEXTPATTERN (not NEXTSECTION); the position is BEATNUMBER (the
beat within the pattern, from 1) with CURRENTPATTERN; songs get a code
bank of their own (minimum RAM 320 KB); how users who want only parts
of Logo might unload the rest is to be talked about later.

## Milestone: finish the editor (scoped with Tim 2026-12-20)

The four planned keys, in this order:

1. **F6 Find** (in the editor itself, so it is quick). A bar opens above
   the key line, filled with the last search text. Enter finds the next
   match after the cursor; while the bar is open, Down/Up go to the
   next/previous match, wrapping round with a short message. Esc (or
   F10) closes the bar and leaves the cursor on the match, ready to
   edit; F6 then Enter carries on with the same text, so "edit, find
   next, edit" takes two keys. Case follows CASEIGNOREDP. Replace comes
   later in the same bar.
2. **Run Logo and come back:** a key leaves the editor with a request
   (and the cursor line), the library's `.edit` runs a Logo procedure
   on the text, and the editor reopens with the result and the cursor
   where it was (F2's save-load-reopen already works this way). F1, F7
   and F8 are then library procedures, costing no code bank space.
3. **F8 Load / Save As:** a file picker written in Logo, in the bottom
   area (no dialog box): FILES and DIRS in a list, arrows to choose,
   typing filters, Enter picks; folders open. F8 inserts the file at
   the cursor; Save As uses the same picker plus a line for a new name.
4. **F7 Format:** a formatter written in Logo, named by a variable so
   users can swap in their own. First version re-indents only: keeps
   the line breaks, indents inside TO...END and by open `[` depth, tidies
   spaces, and leaves comments, bars and quoted words alone. Splitting
   and joining instructions needs every procedure's arity and is a
   possible later step. Slow on the X16 is fine; having it matters.
   Also a good project example for part 4.
5. **F1 Help:** the full "Logo by example" entry for the word under the
   cursor, examples included, like Hoogle; also a HELP command at the
   prompt. One large HELP.TXT plus an index (name, offset, length),
   generated from the reference by a script: one file open, read with
   SETREADPOS, no FAT trouble with names like `macro?` or `.macro`, and
   no directory of hundreds of small files. Needs the reference
   written first, so it comes last.

## Order of work

1. Part 2, with the printed-output check in the tooling (done).
2. Part 3 (done).
3. Advanced file access milestone, then part 4 (done).
4. Part 5 (with 640x480 pictures in the tooling) (done).
5. Sound engine (design agreed 2026-12-20), build in stages; then part 6.
   Finish the editor: scope with Tim, then fit it in.
6. The audit: code, docs and comments.
7. Part 7 (Forth, done 2026-12-30), then part 8 (games).
8. The reference grows alongside each part.
9. Later: code shrinking below 256 KB (without the editor), cartridge
   packaging and the open pull request, discussed together.
