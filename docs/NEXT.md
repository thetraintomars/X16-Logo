# Next steps

Working log of what to do next; the roadmap and history are in
[PLAN.md](PLAN.md) §8. Updated 2026-12-08 (Steps 5a-5c, 5d-1 done;
`main` at 6290ba6, all tests pass on host and x16emu 2 MB / 512 KB).

## Resume here

**Waiting on a decision — the parser and the 6502 stack** (details in
"Known bug" below). The parser crashes the X16 above ~15 nested
brackets. Options put to Tim:
- A: lower `DEPTH_MAX` to ~8 (from measurements) + a 6502-stack-pointer
  guard as a safety net. ~1 hour; deep expressions get "Expression too
  complex".
- B: make the parser, reader and printer non-recursive (working state on
  the evaluator stack in banked RAM, like the GC and `EQUALP`), no depth
  limit. ~half a day. **Recommended: B, plus A's guard as a safety net,
  done before the loop primitives.**

**Then, in order:**
1. Loop primitives in C (decided 2026-12-08): `FOR FOREACH WHILE UNTIL
   DO.WHILE DO.UNTIL`, UCBLogo behaviour (`STOP` in `FOREACH`'s template
   skips to the next item; `OUTPUT` outputs from the procedure). Bodies
   run in the caller's context like `REPEAT`; `?`/`FOR` variables in a
   template-style frame that `OUTPUT` passes through. Bank 6 or 8. Check
   each against UCBLogo (`make ucb-compare`, probe files) and benchmark.
2. 5d-2 library loading, 5d-3 the library in Logo (the loops are no
   longer in it), 5e wrap-up.

**How to work (set up 2026-12-08):**
- Reference interpreter: UCBLogo 6.2.5 at `~/opt/ucblogo/bin/ucblogo`
  ([UCBLOGO.md](UCBLOGO.md)). Probe behaviour with small .lg files
  before deciding; don't trust memory or the manual alone.
- `make emu-logo-test` prints each test's C-stack and 6502-stack peaks;
  anything that nests must be checked there (the host can't show it).
- The build fails if C stack room drops under 1 KB (now 1,199 bytes).

## Open checks (need a person at the emulator / real X16)

- [x] Line editor at the prompt (`make run`): keyboard confirmed working
      2026-12-08 (after the REPL moved to bank 7).
- [ ] Turtle sprite colours (emulator GIF screenshots quantise colours;
      shapes in them are exact).
- [ ] Is the 16×16 rainbow turtle readable, or use a simpler shape?
- [ ] LOGO.PRG + LOGO.BNK on real hardware (SD card), 512 KB and 2 MB.

## Step 5 — words, lists, arrays, property lists, Logo library

Already built: `FIRST BUTFIRST/BF LAST BUTLAST/BL FPUT LPUT LIST SENTENCE/SE
WORD COUNT ITEM EMPTYP WORDP LISTP NUMBERP EQUALP` (and `?` forms), `MAKE
THING LOCAL NAMEP RUN IF IFELSE REPEAT REPCOUNT STOP OUTPUT`, arithmetic.

Code-size note (2026-12-08): bank 1 (reader/parser) 5.9 KB, bank 3
(data/logic/misc/plists) 7.5 KB, bank 6 (arrays) 4.9 KB, bank 7 (REPL)
2.1 KB, bank 8 reserved. New primitives go in bank 6 or 8.

Checkpoints (commit, push, tick here and in PLAN at each):

- [x] **5a More word and list primitives** (bank 3, `src/prims/words.c`):
      `MEMBERP/MEMBER? MEMBER SUBSTRINGP/SUBSTRING? BEFOREP/BEFORE? ASCII
      CHAR UPPERCASE LOWERCASE REVERSE GENSYM QUOTED ARRAYP/ARRAY?
      FIRSTS BUTFIRSTS/BFS` (UCBLogo behaviour with case ignored;
      `ARRAYP` is FALSE until 5b). Test `tests/words2.lg` (edge cases,
      errors, GC loop); host and x16emu pass.
      *Done* 2026-12-08. Bank 3 grew 4.2 → 6.3 KB (1.8 KB left), so 5b
      goes in a new code bank 6. The bank-3 files now share two 256-byte
      text buffers (`txt_a`, `txt_b`), saving 512 bytes of low RAM.
      `REMOVE` moves to the library (5d).
- [x] **5b Arrays** (new code bank 6, `src/prims/array.c`): `ARRAY
      (ARRAY n origin) MDARRAY LISTTOARRAY ARRAYTOLIST ARRAYP ITEM SETITEM
      .SETITEM MDITEM MDSETITEM .EQ .SETFIRST .SETBF`; `{a b c}` and
      `{a b}@0` literals in the reader; printer shows `{...}@origin`;
      `EQUALP` compares arrays by identity; `FIRST` of an array is its
      origin; `COUNT` works on arrays. Test `tests/arrays.lg`.
      *Done* 2026-12-08. Storage: header `T_ARRAY` over a 3-way tree of
      `T_AVEC` nodes (3 handles each), walked with base-3 digits taken by
      subtraction (no division); missing subtrees read as `[]`, so a new
      array is one node. O(log n) access, ~4 bytes per member when full
      (a list costs 8). Max length 16383. Benchmarks (real speed): 500
      `SETITEM` + 500 `ITEM` 1.98 s (`bench/array.lg`); the same on a
      list 3.65 s (`bench/listitem.lg`). Bank 6 is 4.9 KB; bank 1 7.9 KB
      (287 bytes left, after the reader's `{}`); low RAM: soft stack now
      starts ~2 KB above the end of BSS. LOGO.BNK packs code banks 1-4,
      data bank 5, code bank 6 (`.bank5` dropped from the linker overlay:
      an empty overlay section broke `.bank6`'s load address).
- [x] **5c Property lists** (bank 3, `src/prims/plist.c`): `PPROP GPROP
      REMPROP PLIST PLISTP/PLIST? PLISTS`. Stored in the `T_BIND` c field
      as `[prop value ...]`; names fold case, numbers name the word they
      spell, property names compare as `EQUALP`; new properties go at the
      front and `PLIST` outputs the list itself (UCBLogo). `PLISTS`
      outputs `[[] [] [names]]`. Test `tests/plists.lg` (incl. GC).
      *Done* 2026-12-08. Bank 3 now 7.5 KB (700 bytes left): new
      primitives go to bank 6 (3.2 KB free) or the reserved bank 8.
      Later (Step 7 workspace): `ERPL ERPLS`, and `PLISTS` must skip
      buried (library) names.
- [ ] **5d Logo library**, in three commits:
  - [x] **5d-1 `APPLY`/`INVOKE` and templates** (2026-12-08). Word
        templates name a procedure; `[? * 2]`/`[?1 + ?2]` explicit slots;
        `[[x y] :x + :y]` lambda; `[[x] [line] [line]]` procedure text.
        A list template becomes an anonymous `T_PROC` (flags `PF_RUN`:
        body runs like `RUN` so its last value is the output; `PF_SLOTS`:
        inputs `?1..?n` and `?`), cached by (template, #inputs) in bank 6
        (`src/prims/template.c`, cache marked by the GC). The parser reads
        a bare `?`, `?N` or `#` that isn't a procedure as a variable.
        Tail calls through `APPLY`/`INVOKE` reuse the frame. Up to 31
        inputs. Test `tests/templates.lg`. Speed: existing benchmarks
        unchanged; `bench/apply.lg` (200 `INVOKE [? * ?]`) 1.12 s vs
        1.04 s calling a procedure directly (`bench/applycall.lg`).
        *Differences from UCBLogo:* `STOP`/`OUTPUT` inside any template
        leave the template, not the procedure that called `APPLY`;
        no `(? n)` form or `?REST`. Revisit with the literature suite.
        *Low RAM:* `apply()` loops on what `control()` returns so
        `user_call` keeps one call site (two call sites stopped LTO
        inlining it: +1 KB resident and a call per procedure call).
        `tools/check_banks.py` now reports C stack room (1,615 bytes)
        and fails below 1 KB.
  - [ ] **5d-2 Loading library files**: core loaded at start-up from SD
        (`LOGOLIB.LG` next to LOGO.PRG; host reads `lib/logolib.lg`),
        autoload of `LOGOLIB/X.LG` on "I don't know how to X", buried
        library procedures. Measure load time from SD on the X16.
  - [ ] **5d-3 The library**: `MAP MAP.SE FILTER FIND REDUCE FOREACH FOR
        WHILE UNTIL DO.WHILE REMOVE REMDUP COMBINE TRANSFER CASCADE`,
        tests compared with UCBLogo behaviour.
- [ ] **5e Wrap-up**: README command list, PLAN, benchmarks (e.g. `MAP`
      over 500 items, array fill/sum), size report.

Design decisions (2026-12-05):
1. Arrays: **chunked nodes** first. Revisit if the literature test suite
   (below) shows array-heavy programs are too slow.
2. Property lists: in the word's binding node (`T_BIND` c field, already
   reserved for this) — no cost to programs that don't use them.
3. Library loading, three layers:
   - a small **core** loaded at start-up (`MAP FILTER REDUCE FOREACH FOR
     WHILE UNTIL`, and anything the core itself needs);
   - **autoload**: on "I don't know how to X", look for `LOGOLIB/X.LG`
     on the SD card, load it and retry (UCBLogo's scheme) — the rest of
     the library costs nothing until used;
   - programs can `LOAD` library files they need explicitly (Step 7
     `LOAD`; a program file may start with `load "lib/turtles`).
   Library procedures are buried (hidden from listings and `ERALL`).

## Known bug: parser depth on the 6502 stack (found 2026-12-08)

The parser, reader and printer are recursive C. Each recursive parser
call pushes a return address and four saved zero-page registers on the
256-byte 6502 hardware stack: about 11 bytes per bracket level and 16
per nested prefix call, on a base of about 75. 16 nested brackets fill
the page, but the parser's own limit (`DEPTH_MAX`) is 24, so
`print ((((((((((((((((((((1 + 2))))))))))))))))))))` crashes the X16
(the host is fine). Present since Step 2. Measured with the stack
high-water marks that `tools/emu_logo_test.sh` now reports.
Options: see "Resume here" at the top. Until fixed, `tests/cstack.lg`
stays within measured-safe depths (10 brackets: 189 of 256 bytes).
Fixed already: `EQUALP` crashed at 40 nested lists (also 6502 stack);
it and `SETITEM`'s loop check are no longer recursive.

## Differences from UCBLogo (found 2026-12-08, `make ucb-compare`)

Reference: UCBLogo 6.2.5, see [UCBLOGO.md](UCBLOGO.md). To decide:

- ~~STOP/OUTPUT in templates and loops~~ *decided and done 2026-12-08*,
  see UCBLOGO.md "Decisions": templates match UCBLogo; `STOP` in
  `REPEAT` ends the procedure (deliberate); loops become C primitives.
  Also fixed a tail-call bug (an unused value leaked out as the output).
  Recursion through a `?`/lambda template in tail position no longer
  reuses the frame (templates always get their own frame).
- ~~Bugs on our side~~ *fixed 2026-12-08:* `PLIST` outputs a copy;
  arrays print without `@origin`; evaluating `{...}` makes a new array
  each time (an array inside a quoted list is shared data); `MDITEM []`
  outputs the array.
- **Error messages:** UCBLogo names infix operators (`/ doesn't like 0`),
  shows the offending line after `in proc`, and shows the empty word as
  `||`. Ours: `quotient doesn't like 0`, no line. (Step 7 friendly errors.)
- **Named-slot formals:** UCBLogo doesn't accept `[[:x] ...]`; ours
  strips the colon.
- **Deliberate:** numbers are 32-bit floats (6 significant digits, UCBLogo
  has 15) and integers above 2^31 become floats; `RECYCLE` and `ABS` are
  extras; `NODES` outputs the free node count (UCBLogo: a list); `CHAR`
  rejects codes above 255; `.SETBF` requires a list; `.EQ 3 3` is TRUE
  (small integers live in the handle; UCBLogo boxes every number).

## Compatibility suite from the literature (after Step 5, ongoing)

Run programs from 60 years of Logo books and papers to find gaps:
Papert *Mindstorms*, Abelson & diSessa *Turtle Geometry*, Harvey
*Computer Science Logo Style* (vols 1–3), Logo manuals (MIT, Terrapin,
LCSI, UCBLogo), magazine listings. Collect them under `tests/literature/`
with expected output (text, and screen checksums for drawings), noting
source and dialect; record each gap as a NEXT.md item. Check licences
before committing listings (PLAN §10): cite and summarise, or keep
long copyrighted listings out of the repository.

## Backlog (not scheduled; pick when useful)

Speed (keep the 20% bar for risky changes, tests first):
- Faster lines: VERA FX line helper, or assembly Bresenham with VERA
  auto-increment (~390 → <60 cycles/pixel).
- Turtle maths: avoid 32-bit multiplies in `fix16_mul` for ±1/0 sines;
  cache sin/cos of the current heading.
- Evaluator inner loop in assembly (biggest remaining win; large job).
- Branch `stack-window` (low-RAM stack window): revisit only together
  with the assembly evaluator.

Features already planned elsewhere: Step 6 sound (PSG `TONE`, FM `PLAY`,
background queue), Step 7 editor/`SAVE`/`LOAD`, Step 8 extras (`FILL`,
`LABEL`, 640×480 4-colour mode with dithering, multiple turtles,
mouse/joystick, ROM cartridge), Step 9 games (sprite motion, `WHEN`
events, tiles), §11 Forth.

Housekeeping:
- `.elf` side files read back as zeros on the exFAT volume; the build
  keeps a `cp` copy (`LOGO.elf`). Re-test if macOS's exFAT driver
  changes.
- Low RAM: C stack room 1,199 bytes; measured peak use 951 (tests incl.
  `cstack.lg`). The emulator tests report both stacks' high-water marks.
- ~~Bank 1 full~~ *Done 2026-12-08:* the REPL (`repl.c`) moved to code
  bank 7 (2.1 KB), reaching `reader_parse`/`proc_define` in bank 1
  through resident wrappers; bank 1 now 5.9 KB (2.2 KB free). Code
  banks 1-8 reserved (stack from bank 9, heap from 17); minimum RAM
  200 KB, full heap still from 512 KB.
