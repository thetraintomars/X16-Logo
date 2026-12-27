# X16 Forth: design and prototype

Status: **phase 1, the prototype**, started 2026-12-27. The code is in
`forth/`. This note records the decisions, how the prototype is built,
what it measured, and what comes next. PLAN.md §11 has the original
aims: the three-layer teaching machine (Logo, Forth, assembly), and
Logo calling Forth.

## Decisions (Tim, 2026-12-27)

- **Modern Forth (Forth 2012)**, with Tali Forth 2 as the guide. Tali is
  public domain (COPYING.txt in github.com/SamCoVT/TaliForth2, the
  maintained fork). Code borrowed from it is recorded in
  docs/THIRD_PARTY.md; so far none is, only its techniques.
- **16-bit cells**, with double cells for 32-bit values.
- **Logo's names for the X16 words where reasonable** (`FORWARD`,
  `SETPC`, ...), so learners can compare the two languages.
- **Start the prototype now**, before the guide review and the new
  hardware. Forth must reach the new hardware too (the MIDI UART card),
  through the same code as Logo.
- Forth has a full feature set of its own: the common words, files,
  graphics and sound. It runs on its own (FORTH.PRG) or from Logo, and
  uses the same full-screen editor.

## How the prototype is built

`forth/build.sh OUT [flags]` builds `FORTH.PRG` and `FORTH.BNK` (banks
1-3). `-DFORTH_TEST_FILE` makes the build that reads `TEST.IN`, for the
emulator tests (`forth/tests/`) and benchmarks (`forth/bench/`), with
x16-kit/emutest's tools.

| Where | What |
|---|---|
| Resident (`main.c`, `resident.s`) | loading, reading lines, the word headers, error frames, calls between banks, the data-bank helpers |
| Bank 1 (`sys.c`, C) | the outer interpreter, the compiler, the words written in C |
| Bank 2 (`sys2.c`, C) | start-up, number printing, `WORDS`, error messages |
| Bank 3 (`kernel.s`) | the kernel (about 1 KB of primitives), then the first user words |
| Banks 4-10 | more code banks: each starts with a copy of the kernel |
| Bank 11 | data space: variables, `ALLOT`, `,`, strings |

- **Subroutine threaded:** a call is a `jsr`. Short primitives (`DUP`,
  `+`, `@`, `I`, ...) are copied inline. Numbers, constants and
  variables compile as code that pushes the value. `IF`, `UNTIL` and
  `LOOP` compile to inline tests and jumps.
- **The data stack** is in zero page, with X as its pointer, 16-bit
  cells, growing down (as in Tali). It holds 28 cells, with 8 bytes
  spare at each end.
- **The return stack is the 6502's own.** `>R`, `R>` and `R@` work only
  inside a definition.
- **The loop stack** is separate: four small resident arrays, 15 levels.
  Each level keeps the classic "counter = index − (limit xor $8000)", so
  `LOOP` is one add and an overflow test.
- **An xt is one cell:** 3 bits for the code bank, 13 for the address in
  it. That allows 8 code banks, about 55 KB of compiled code.
- **The kernel is at the same address in every code bank,** so any
  definition can call it with a plain `jsr` or copy it inline. A call to
  a word in another code bank is `jsr r_farcall` with the bank and
  address after it. A definition always fits in one bank: `:` moves to
  the next bank when fewer than 1 KB are left.
- **Data space is a separate bank.** Code runs in the $A000 window, so
  a variable can't sit beside it. `@` and `!` on an address from $A000
  up switch to the data bank briefly, from resident code. Addresses
  below $A000 are ordinary RAM.
- **Words written in C** have a 6-byte stub after the kernel (`lda #id`,
  `jsr f_sys`, `rts`). `f_sys` maps bank 1 and calls `sys_dispatch`.
- **Errors** unwind like `longjmp`. Each C-to-Forth entry
  (`forth_execute`, `f_guard`) saves a frame: the 6502 stack pointer,
  the C stack pointer, and the 12 bytes of callee-saved registers. Code
  cut short never restores those registers itself, and the first version
  hung after an error without them. An error from C called by Forth
  called by C unwinds one frame at a time.
- **No silent failures:**
  - **Return stack:** checked at each `RECURSE`, `EXECUTE` and far call.
    It gives "Return stack full (calls nested too deep)".
  - **Data stack:** checked at each loop's back edge, and after each
    word typed at the prompt. It gives "Stack full" or "Stack empty".
  - **Division by zero and DO nesting** are checked as well.

The prototype has about 100 words: the stack, arithmetic, comparison
and memory words, `: ; IF ELSE THEN BEGIN UNTIL AGAIN WHILE REPEAT DO
?DO LOOP +LOOP LEAVE UNLOOP EXIT RECURSE`, `VARIABLE CONSTANT CREATE
ALLOT , C, HERE ' ['] EXECUTE IMMEDIATE LITERAL`, `UM* UM/MOD /MOD M+
D.`, `. U. .S CR EMIT TYPE ." .(`, `BASE DECIMAL HEX`, and `$ # % 'c'`
numbers. It doesn't have `DOES>`, strings beyond `."`, files, graphics,
sound or the editor yet.

## Measured (x16emu at real speed, 512 KB, 2026-12-27)

Forth runs each program many times; the table gives the time for one
run. The Logo times are tests/bench's baseline.

| Program | Logo | Forth | Faster |
|---|---|---|---|
| `fib 15` (1,973 calls) | 3.28 s | 51 ms | 65× |
| sum 1 to 1000 in a counted loop (`forloop`) | 1.33 s | 17.5 ms | 76× |
| `while` loop with two variables, 1,000 times (`whileloop`) | 2.16 s | 66 ms | 33× |
| the same with data space in ordinary RAM | | 50 ms | 43× |
| recursion, per call (`deeprec`) | 1.7 ms | about 20 µs | about 85× |

- **The data bank's cost:** a loop that uses variables runs about 33%
  slower with them in the data bank than in ordinary RAM (66 ms against
  50 ms). Standalone FORTH.PRG can keep data space in ordinary RAM;
  inside Logo there is no room for that, so it will use the data bank.
- **The return stack limits recursion depth:** 88 calls deep in
  FORTH.PRG. Logo's `deeprec` recurses 1,000 deep, which no Forth using
  the 6502's own stack can do. Inside Logo the limit will be lower,
  since Logo's C code also uses that stack.
- **Sizes:** the kernel is 1,043 bytes; banks 1 and 2 hold about 6.0 KB
  and 2.6 KB of C. The resident part, with 8 KB of word headers, ends at
  $3A2F.

## Next

- **Phase 1, still to do:**
  - Speed-ups, measured one at a time:
    - a variable followed by `@` or `!` compiled as one access;
    - a comparison followed by `IF` compiled as one test;
    - a call just before `;` compiled as a jump.
  - The return stack's depth from inside Logo.
- **Phase 2, FORTH.PRG on its own:**
  - Forth 2012 Core and Core Extensions: `DOES>`, `S"`, `EVALUATE`,
    `POSTPONE`, `[IF]`, and the rest.
  - Exceptions (`CATCH`, `THROW`), and the Double, String and File
    Access word sets.
  - Word headers moved out of resident RAM.
  - Tests against the Forth 2012 test suite, if its licence allows.
- **Phase 3:** graphics, turtle, sound and sprite words over the
  existing C services, the new hardware (MIDI), and the editor.
- **Phase 4:** Forth inside Logo (`FORTH`, `FORTHLOAD`,
  `FORTHDEFINE`).
- **Phase 5:** the docs, and a guide section on moving a slow Logo
  procedure into Forth.
