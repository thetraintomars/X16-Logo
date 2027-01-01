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
1-5). `-DFORTH_TEST_FILE` makes the build that reads `TEST.IN`, for the
emulator tests (`forth/tests/`) and benchmarks (`forth/bench/`), with
x16-kit/emutest's tools.

| Where | What |
|---|---|
| Resident (`main.c`, `resident.s`, `fbank.c`) | loading, reading lines, the routines that reach the word headers, error frames, calls between banks, the data-bank helpers, the far memory bytes (FAR@ ... FAR-FILL), the bank allocator; the fast area (8 KB) |
| Bank 1 (`sys.c`, C) | the outer interpreter, the code-making helpers and the peephole, control structures |
| Bank 2 (`sys2.c`, C) | start-up, `WORDS`, error messages, `INCLUDE-FILE INCLUDED INCLUDE REQUIRED REQUIRE` |
| Bank 3 (`sys3.c`, C) | the C words that don't compile: output, numbers, data space, `BASE`, `DEPTH`, ... |
| Bank 4 (`sys4.c`, C) | the compiling words that define words or parse strings: `CONSTANT` ... `CREATE DOES>`, `' CHAR`, `." S" ABORT" EVALUATE POSTPONE` |
| Bank 5 (`sys5.c`, C) | the File Access word set |
| Bank 6 (`sys6.c`, C) | the X16's own words: graphics, with x16-kit/gfx's 320x240 lines; the X16 words' names |
| Bank 7 | the sound engines: x16-kit/psg's and fm's voices, x16-kit/song's drum kit and mailbox reader |
| Bank 8 (`sys8.c`, C) | the sound words, with psg's tones and BGTONE's queue, fm's PLAY and BGPLAY's queue |
| Bank 9 (`sys9.c`, `sprite9.c`, C) | the song words, with x16-kit/song's drum names; the sprite words that don't move sprites; EDIT's Forth source (its prelude) |
| Bank 10 | x16-kit/song's player, its task and the patterns' store (the rest of the bank, about 4 KB) |
| Bank 11 (`sys11.c`, C) | the turtle words, with x16-kit/turtle's engine and its hooks (its lines past the edges are in bank 7) |
| Bank 12 | data: the turtle's sprite images (x16-kit/turtle's TURTLES.BIN) |
| Bank 13 (`turtle13.c`, `gfx13.c`, C) | x16-kit/gfx's 640x480; the turtle words bank 11 has no room for (LABEL FILLED TELL WHO DISTANCE, the moving turtles' words); SETXOR FILLRECT LABELAT FILLPOLY |
| Bank 14 | x16-kit/edit: EDIT's editor and its screen |
| Bank 15 | x16-kit/gfx's fill side (its helpers, the flood, the text, the polygons, the rectangles) |
| Bank 16 (`sys16.c`, `tmotion.c`, C) | the sprite words, with x16-kit/sprite's motion (its C, table and 60 Hz task); the moving turtles (their hooks, trails) |
| Bank 17 (`dos17.c`, `far17.c`, C) | the file system's words, with x16-kit/dos; far memory's FAR-BUFFER: and FAR-UNUSED; x16-kit/turtle's stored turtles (TELL) |
| Bank 18 (`edit18.c`, C) | EDIT's words (over x16-kit/edit in bank 14); room to grow (6.5 KB free) |
| Bank 19 (`kernel.s`) | the kernel (about 2 KB of primitives), then the first user words |
| Banks 20-26 | more code banks: each starts with a copy of the kernel |
| Banks 27-29 | data space, 24 KB at $A000-$FFFF (a page of 8 KB each): variables, `ALLOT`, `,`, strings; `PAD` at its top |
| Bank 30 | the word headers' fields (xt, value, flags, ...): up to 1,000 words |
| Bank 31 | the words' names: 8,188 bytes |
| Bank 32 | the names' hash: 256 bucket heads and each word's next (hdr18.c) |
| From bank 33 up | far memory (FAR-BUFFER:), as it is asked for |
| The highest free banks | handed out by the allocator (fbank.c) while they're needed: the prompt's history (1 bank, the last 32 lines), EDIT's text and clipboard (5, from the first EDIT), the sprite images while EDIT's screen is up (2: it uses their VRAM, $14400-$183FF, as X16 Logo's does), a listing's names while DIR sorts them (2-5) |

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
- **Data space is in separate banks.** Code runs in the $A000 window, so
  a variable can't sit beside it. Data space is 24 KB at $A000-$FFFF,
  three pages of 8 KB in banks 27-29 (a page table: $A000-$BFFF is page
  0, $C000 page 1, $E000 page 2), so data space addresses are ordinary
  16-bit cells. `@` and `!` on an address from $A000 up map its page's
  bank briefly, from resident code; page 0 has the shortest path. A
  cell at a page's last byte ($BFFF, $DFFF, $FFFF) goes a byte at a
  time. Addresses below $A000 are ordinary RAM.
- **The fast area** (Tim, 2026-12-29: "keep some important things
  close"): 8 KB of ordinary resident RAM. `FAST` sends what `HERE`,
  `ALLOT`, `,`, `VARIABLE`, `CREATE` and the rest make there, `BANKED`
  back to data space (the start); each place keeps its own `HERE`, and
  `UNUSED` is the current one's room. A variable there is a plain
  `lda`/`sta` when compiled: whileloop with its two variables in the
  fast area (bench/fastloop.fs) takes 2.23 s against 5.38 s. MARKER puts
  both places back, and which was in use.
- **Far memory** (Tim, 2026-12-29: "if someone is using the 2MB machine
  they will want to have all of it"): every RAM bank the system isn't
  using, about 1.8 MB on 2 MB and 200 KB on 512 KB. A far address is a
  double cell, bank * 8192 + offset, so `M+` and `D+` step through
  it across the banks; one with a high cell of 0 is an ordinary address
  (data space, the fast area, RAM below $A000), so the words below move
  between all three. `FAR-BUFFER: ( u "name" -- )` makes u bytes (not
  cleared), name gives their far address, each buffer after the last;
  -8 when there's no room. `FAR@ FAR! FAR-C@ FAR-C!` (a cell low byte first, as
  `@`; one across a bank's end is fine), `FAR-MOVE ( fa1 fa2 u -- )` (as
  MOVE: overlapping is fine), `FAR-FILL ( fa u c -- )`, `FAR-UNUSED ( -- ud
  )`. A far address past the machine's banks (on 512 KB, bank 64 and up
  would be bank 0's again, the KERNAL's), or an ordinary run past $FFFF,
  is -9 "No such far address", before a byte is touched. Far addresses
  below bank 33 reach the system's own banks: reading is harmless,
  writing breaks Forth. MARKER gives far memory back. The bytes are resident assembly
  (resident.s r_ffetch ...: kernel words call them, as they map other
  banks): a loop of 10,000 `FAR@ FAR!` pairs with its address arithmetic
  takes 1.27 s, and FAR-MOVE about 14 µs a byte. (Called F@ F! FC@ FC!
  FMOVE FFILL until 2026-12-31: renamed, as F@ and F! are Forth 2012's
  Floating-Point names; "Later: floating point", below.)
- **The bank allocator** (fbank.c, resident): the banks past the fixed
  ones (to 32) are handed out and given back. Far memory grows up from
  bank 33; the system's scratch takes the highest free run, so the two
  meet only when the machine is full. 64 banks on 512 KB, 255 on 2 MB.
- **The peephole** (`sys.c`) remembers the last two things compiled and
  rewrites them when the next word allows:
  - **A literal followed by `@ ! C@ C! +!`** (a variable, or a constant
    address) becomes one access to that address. Below $A000 it is plain
    `lda`/`sta` on the address; in the data bank it is `ldy #lo`,
    `lda #hi`, `jsr` a resident helper that maps the bank.
  - **A comparison followed by `IF`, `WHILE` or `UNTIL`** becomes one
    test and branch, without making a flag. A literal just before the
    comparison becomes the test's immediate operand (`dup 2 < if`).
  - **A call just before `;` or `EXIT`** becomes a jump, so a
    definition that ends by calling itself or another word doesn't use
    the return stack for that call.
  - **Branch targets are never rewritten:** every word that marks or
    patches one (`THEN`, `BEGIN`, `DO`, ...) clears the record first.
    `forth/tests/peephole.fs` checks each case against the plain words.
- **The word headers** are in two banks: bank 30 has parallel arrays
  (xt, value, flags, inline length, name offset: `struct htab`, main.c),
  bank 31 the names, each a length byte then the characters. `find`
  maps the fields' bank and then the names' for each word it looks at. Only four resident
  routines map that bank: `find`, `add_header`, `hdr_flags` and
  `hdr_name`, and each puts the caller's bank back. `find` and
  `add_header` copy the name they are given into the resident `hname`
  first, because the caller may pass a name in its own bank (bank 2's
  start-up table).
  `find` returns the index and leaves the word's fields in the resident
  `hd`. Names are 31 characters at most (Forth 2012's minimum); a longer
  one gives "Name too long", whether it is being defined or looked up.
  Case doesn't matter, and `WORDS` shows names as they were typed.
- **`CREATE ... DOES>`**: CREATE's word is the literal of its data
  address, `rts`, and 6 spare bytes. `DOES>` compiles only `jsr r_does`
  (resident.s), and the DOES> part follows it. When the defining word
  runs, `r_does` takes its own return address off the 6502 stack: that
  is where the DOES> part starts, in the code bank now mapped, so it
  makes that an xt and runs `(does)` (sys3.c's `do_does`). Taking the
  return address also ends the defining word. `do_does` turns the new
  word's `rts` into `jmp` to the DOES> part (the same code bank) or
  `jsr r_farcall` / bank / address / `rts` (another one), and clears its
  literal flag so it is called from then on. It refuses ("Needs a word
  made by CREATE") if the newest word isn't CREATE's. `>BODY` reads the
  data address back out of the literal; it refuses a word whose code
  doesn't start with one, but can't tell a CREATE word from a colon
  definition that starts with a number.
- **Strings:** `."`, `.(`, `S"` and `(` skip the one blank after the
  word, and keep any more. A compiled `S"` puts the string in data
  space and compiles its address and length; typed at the prompt, it
  goes into one of two 80-byte resident buffers in turn (Forth 2012's
  File word set asks for at least two), so two strings can be in use at
  once. `EVALUATE` copies its string into `tib`, interprets it, then
  puts back the line that called it, which waits on the C stack (160
  bytes for each level of `EVALUATE`). Its string is at most 159
  characters, as `tib` is; longer ones, and an `S"` over 80 at the
  prompt, give "String too long". An error inside `EVALUATE` stops the
  whole line, as one in the line itself would.
- **`POSTPONE`:** for an immediate word it compiles a call (the C
  words' stubs are callable too, so `POSTPONE IF` works). For any other
  word it compiles the word's header index and `(postpone)`, which then
  compiles the word just as the interpreter would: copied inline, a
  literal, or a call. Copying matters for `>R` and `R>`, which can't be
  called. `COMPILE,` compiles a call to its xt, so it shouldn't be given
  `>R`, `R>` or `R@`.
- **The peephole and POSTPONE:** `sys_dispatch` itself clears the
  peephole's record for every word but the few that read it, because
  POSTPONE's code reaches words like `THEN` through `f_sys`, not
  through the interpreter. `forth/tests/postpone.fs` has a word that
  compiles a variable and `THEN` and is followed by `@`; without the
  clearing, the two were fused across the branch target and the test
  crashed.
- **`[IF] [ELSE] [THEN]`:** a false `[IF]`, or `[ELSE]`, sets `skip` to
  1, and the interpreter then only counts `[IF]`, `[ELSE]` and `[THEN]`
  (as Forth 2012's reference version) until it is 0 again. Skipped
  words are never looked up. As it is a state rather than a loop that
  reads lines, it works across lines and inside `EVALUATE`. An error
  sets it back to 0.
- **Words written in C** have a 6-byte stub after the kernel (`lda #id`,
  `jsr f_sys`, `rts`). By its number, `f_sys` maps bank 1 and calls
  `sys_dispatch` (below 48), bank 2 and `sys_dispatch2` (48-63), bank 4
  and `sys_dispatch4` (64-127), bank 3 and `sys_dispatch3` (128-191),
  or bank 5 and `sys_dispatch5` (192-255). The X16's own words have a
  second set of numbers, with stubs of their own (`jsr f_x16`; their
  headers' value is 256 + the number): `f_x16` maps bank 6 for 0-63
  (graphics; and FILLAT), bank 8 for 64-127 (sound), bank 9 for 128-159
  (songs), bank 16 for 160-191 (sprites: those that don't move sprites
  go on to bank 9 through one FAR stub) and bank 11 for 192-255 (the
  turtle).
  Banks 8 and 9 reach the sound engines (bank 7) and the song player
  (bank 10) through `b7_` and `b10_` FAR stubs in main.c.
  Their names are kept in bank 6, which start-up copies out a name at a
  time, as bank 2 had no room. At the prompt the interpreter runs bank
  1's words directly and the others through `sys2_far` ... `sys8_far`. Bank 4's words use bank 1's helpers (`c8`,
  `c_lit`, `c_call`, `pk_clear`, `need_name`, `parse_to`, `code_room`,
  `undefined`) through `b1_*` FAR stubs in main.c: 6 resident bytes
  each, and x16-kit's 44-byte `far_tramp`, about 60 cycles a call, which
  only compiling pays.
- **Errors** unwind like `longjmp`. Each C-to-Forth entry
  (`forth_execute`, `f_guard`) saves a frame: the 6502 stack pointer,
  the C stack pointer, and the 12 bytes of callee-saved registers. Code
  cut short never restores those registers itself, and the first version
  hung after an error without them. An error from C called by Forth
  called by C unwinds one frame at a time.
- **`CATCH` and `THROW`:** `CATCH` is resident (`r_catch`, reached from
  the kernel's `w_catch`, as an xt can't point at resident code). It
  pops the xt, keeps the data stack pointer and the loop stack's depth
  on the 6502 stack, and runs the xt under a frame like
  `forth_execute`'s. Every error unwinds to the innermost frame, so a
  `THROW` or any error inside lands there, with the 6502 stack, the C
  stack, the registers and the bank put back. `CATCH` then restores the
  data stack's depth (not its contents) and the loop stack, and pushes
  the error's Forth 2012 code (`err_std`: -4 stack underflow, -13
  undefined word, ...), or the number given to `THROW`. A word that
  ends normally with the data stack over- or underflowed is caught as
  -3 or -4, since compiled code only checks the stack at a loop's back
  edge. `-1 THROW` is `ABORT`; an uncaught `THROW` says "THROW n not
  caught". `EVALUATE` runs its line under a frame of its own (`f_guard`),
  so the calling line is put back before an error goes on outwards, and
  a `CATCH` can carry on with it. `STATE` isn't restored.
- **Numbers:** `<# # #S #> HOLD HOLDS SIGN` build a number right to left
  in a 40-byte resident buffer (Forth 2012 asks for at least 34 with
  16-bit cells); overflowing it is an error (-17). `.`, `U.`, `D.`,
  `.R`, `U.R` and `.S` use the same code (sys3.c's `show`); `.S` prints
  `<2> 1 2`. A digit is made by short division a byte at a time, as
  BASE fits a byte: C's 32-bit `/` and `%` would each link a library
  routine of about 340 resident bytes. Bank 2 keeps its own small
  printer for the error messages.
- **`ABORT"`** compiles like `S"`, then `(abort")` (bank 3): a true flag
  keeps the message's address and length and stops with code -2;
  uncaught, `on_error` prints the message, and a `CATCH` gets -2.
- **`CASE`** (bank 1): `OF` compiles as `OVER = IF DROP`, using the
  kernel's own words (`c_kword`), so the peephole fuses the test and
  branch; each `ENDOF` jumps to just after `ENDCASE`'s `DROP`, the jumps
  linked through their operands.
- **`VALUE`**'s code is the fused data-bank fetch of its cell (`ldy #lo
  lda #hi jsr r_fetch_ya rts`), copied inline where it is used, so a
  VALUE costs what `variable @` does; `TO` compiles the fused store.
  Copying inline now reads the word's own code bank, not always the
  kernel's (a VALUE may be in any code bank).
- **`DEFER`**'s code is 7 bytes that `IS` and `DEFER!` rewrite (sys3.c's
  `defer_store`): `jmp xt` when xt is in the same code bank or the
  kernel, else `jsr r_farcall` / bank / address / `rts`; bytes 7-8 keep
  the xt, for `DEFER@` and `ACTION-OF`. Until then it stops with "A
  DEFER word has no action yet". `TO`, `IS` and `ACTION-OF` check the
  header's `F_VALUE` / `F_DEFER` flag; `DEFER!` and `DEFER@`, given only
  an xt, can't.
- **`:NONAME`** compiles like `:` with no header (`def_word` is
  `NO_WORD`) and pushes its xt.
- **Names and messages in banks:** a string literal in C is resident
  even in a file whose code and named data are in a bank (the section
  pragma doesn't cover literals). Bank 2's start-up tables now hold
  each name as an array in the table, and the messages and the few
  other literals in banked files use banks.h's `BSTR`. That moved 1,136
  bytes out of resident RAM.
- **Core arithmetic in the kernel:** `SM/REM` (symmetric) divides a
  full double by UM/MOD on the magnitudes, then sets the signs; `/MOD`,
  `/` and `MOD` are `S>D` plus `SM/REM`. `FM/MOD` (floored) corrects
  SM/REM's result when the remainder's sign isn't the divisor's. `M*`
  is UM* on the magnitudes; `*/MOD` and `*/` are `M*` then `SM/REM`, so
  the product never overflows. All assembly: C's 32-bit division would
  link about 340 resident bytes a routine.
- **`STATE` and `>IN`** are constants: the addresses of the interpreter's
  `state` and `tin`, now 16-bit cells. `STATE` holds -1 while compiling.
  Parsing a name consumes the one blank after it, as Forth 2012 has it,
  so `>IN` is past it and `."`, `S"`, `WORD` start just after (before,
  `parse_to` skipped that blank itself, and `>IN` read one short).
- **`WORD`** leaves its counted string at `HERE` without moving it;
  `FIND` takes one and gives the xt and 1 (immediate) or -1. `KEY` and
  `ACCEPT` read the keyboard (`ACCEPT` through the screen editor's
  line); they were tested by typing into x16emu, as the file-driven
  tests can't. `QUIT` returns to the prompt keeping the data stack
  (code -56 to `CATCH`). `ENVIRONMENT?` answers no query.
- **Input:** `REFILL` (main.c) reads the next line from where the
  prompt does, the test file or the keyboard, into `tib` with `>IN` 0;
  for a string being `EVALUATE`d (`SOURCE-ID` -1) it gives false.
  `SAVE-INPUT` keeps `>IN` and `SOURCE-ID`, and `RESTORE-INPUT` puts
  `>IN` back if the source is the same. `PARSE`, `PARSE-NAME` and `WORD`
  share one scanner (sys3.c). `S\"` decodes its escapes in place in
  `tib`, which is safe as no escape is shorter than what it stands for;
  `\n` is a carriage return.
- **`MARKER name`** keeps the header count, the names' length, the
  code pointer and its bank in 7 bytes of data space; running `name`
  puts them back, and data space back to before those 7 bytes.
- **The Forth 2012 test suite** (`make forth-suite`, forth/suite.sh):
  Gerry Jackson's suite with John Hayes's tester, downloaded into `tmp/`
  from a fixed commit and never committed (docs/THIRD_PARTY.md has the
  licences). Until there is `INCLUDED`, the files are joined into one
  TEST.IN in `runtests.fth`'s order: prelimtest, tester, core,
  coreplustest, utilities, errorreport, coreexttest, doubletest,
  exceptiontest, facilitytest, filetest, toolstest, stringtest, each
  loaded with INCLUDED. The test build's
  `ACCEPT` reads the input's next line, so the script puts a line after
  core.fr's ACCEPT test. It needs the network, so it isn't part of
  `make forth-test`.
- **Doubles:** the Double-Number words that only work on the stack are
  inline assembly in the kernel. `M*/` (bank 3) keeps a 48-bit product
  and divides it 16 bits at a time by hand; a quotient too big for a
  signed double is "Result out of range" (-11), and -2^31, which has no
  positive twin, is allowed. `2VALUE` keeps x2 then x1, as `2!`, and
  `TO` tells it from a `VALUE` by its inline length (14 bytes, not 7):
  the header's eight flags are all in use.
- **Strings** (bank 4, `/STRING` in the kernel): every byte goes
  through `d_peek`/`d_poke`, so a string may be in ordinary RAM or the
  data bank. `COMPARE` is case sensitive; REPLACES's names match
  whatever their case, as the suite expects. REPLACES keeps a list in
  data space, newest first, which MARKER trims. `SUBSTITUTE` turns `%%`
  into `%` and `%name%` into its text, once (not again in what it put
  in); any other `%` is copied and the scan goes on after it; n is -1
  if the result doesn't fit and -2 if the two areas overlap (which the
  standard allows). `PAD` is fixed at the top of data space, 84 bytes
  that `ALLOT` never reaches; it used to move with `HERE`.
- **Files** (bank 5, sys5.c): through the KERNAL and CMDR-DOS, with
  the DOS details of Logo's src/hal/x16/file.c and filepos.c (to share
  as one x16-kit module later, docs/MODULES.md). A fileid is the
  logical file number, 4-9. R/O opens the name as it is; W/O and R/W
  open `,S,M` after checking the file is there; CREATE-FILE opens
  `@:name,S,W` (then `,S,M` for R/W). Bytes are written with CIOUT.
  Lines end at LF, CR or CR LF; WRITE-LINE ends one with LF. Each
  file's position is counted as it is read. A `,S,M` file doesn't
  reliably say when its last byte has gone, so a read from one first
  asks the drive ("T") how far its end is; a file read to its end is
  opened again before its position is told or set (the drive closes its
  channel there), as Logo does. RESIZE-FILE writes 0s at the end, or
  copies the start to FORTH.TMP, which then takes the name. An ior is
  -38 (no such file) or -37. INCLUDE-FILE, INCLUDED and the rest are in
  bank 2, reached straight from `f_sys` (each bank crossing costs 6502
  stack, and an included file's lines run inside them): each line goes
  into `tib` and runs under a frame of its own, as `EVALUATE`'s, and an
  error closes the file and puts the calling input back. SOURCE-ID is
  the fileid meanwhile, REFILL reads the file's next line,
  SAVE-INPUT/RESTORE-INPUT keep and go back to a line's place in it,
  and `(` may go on over lines. REQUIRED keeps the names included in a
  data-space list, trimmed by MARKER. THROW of a standard code that has
  an error of ours gives its message (`-38 THROW`: "File not found").
- **The return stack's limit** (RS_LOW, $38): the 6502 stack pointer
  may not go below it, leaving 56 bytes for interrupts as Logo's tests
  do (it was $30). The suite running inside INCLUDED reached 202 bytes
  (exceptiontest's 10-deep recursion and THROW); dispatching the
  INCLUDE words straight to bank 2, not through bank 5, brought it to
  187.
- **The prelude** (sys2.c): words written in Forth, compiled at start-up
  as if typed in, one definition a line. A word that is simplest in
  Forth costs bank 2 about a byte a character of source, and its code
  goes in a code bank, where there is room: the structure words,
  `PAGE EMIT? EKEY EKEY? EKEY>CHAR`, `? DUMP [DEFINED] [UNDEFINED]`. A
  mistake in it is reported at every start, which the tests would see.
- **Facility on the X16:** `AT-XY` is the KERNAL's PLOT, `PAGE` prints
  $93, `KEY?` looks in the keyboard buffer without taking the key (as
  Logo's KEYP), `MS` counts cycles at 8 MHz (250 rounds of 32 a
  millisecond; interrupts make it a little longer), `TIME&DATE` reads the
  real-time clock. `EKEY` is `KEY`. Not yet: the `K-UP` ... `K-F12`
  constants and `EKEY>FKEY`, until the X16's key codes are checked.
- **Tools:** `AHEAD`, `CS-PICK` and `CS-ROLL` work on bank 1's
  control-flow stack (each entry a kind, an address and the LEAVE
  chain); `SYNONYM` copies a header under a new name; `N>R` and `NR>` are
  inline, as they use the 6502 stack. Not yet: `SEE` (it would be a
  disassembler: the code is native, with words inlined),
  `TRAVERSE-WORDLIST` and the `NAME>` words (they need Search-Order;
  the suite skips them without it), `FORGET`, `CODE`/`;CODE`.
- **Graphics** (bank 6, sys6.c) over x16-kit/gfx, the same code X16
  Logo draws with (Forth's `gfx_config.h` puts it in banks 7 and 8):
  `LORES HIRES SETRES RES CLEAN SETPIXEL PIXEL LINE SETPALETTE PALETTE
  SETHIRESCOLORS SETDITHER TEXTSCREEN SCREEN-CHECKSUM`, Logo's names
  with the inputs on the stack (`SETPIXEL ( x y colour )`, `LINE ( x1 y1
  x2 y2 colour )`, `SETPALETTE ( n r g b )` in percent as Logo, rounded
  the same way). 320x240 is the KERNAL's mode $80, set (with gfx's
  320x240) by the first graphics word, so gfx keeps mode $80's layer 0.
  640x480 is the KERNAL's mode 0 (80x60 text at its scale) with the text
  background made colour 0 (transparent) and layer 0 turned on: mode
  $80's text layer only manages 40x30, and its other cells covered the
  bitmap (seen in x16emu: the checksums were right, the screen wasn't).
  The colours are the KERNAL's control codes, so the tests' output has
  them as `\X90\X01\X05\X93`. `PIXEL` reaches gfx_read in bank 7
  through a FAR stub. Not yet: `PENREVERSE` (XOR) and `FILL`, with the
  turtle.
- **Sound** (bank 8, sys8.c; the engines in bank 7) over x16-kit/psg and
  x16-kit/fm, the code X16 Logo plays with, with Logo's names and voice
  numbers (1-16 the PSG, 17-24 FM) and the inputs on the stack: `TONE
  BGTONE ( hz ticks )`, `PLAY BGPLAY ( c-addr u )` in X16 BASIC FMPLAY
  notation (voices 24 and 23), `INSTRUMENT ( n )`, `QUIET`, `SOUND?`,
  `NOTE ( voice pitch ticks )`, `NOTEON ( voice pitch )`, `NOTEOFF
  VOICE? VOICE-LEVEL ( voice )`, `SETWAVE ( voice wave )` (0 square, 1
  triangle, 2 saw, 3 noise), `SETPULSE SETVOLUME ( voice n )`, `SETPAN
  ( voice side )` (1 left, 2 right, 3 both), `SETENVELOPE ( voice
  attack decay sustain release )`, `SETINSTRUMENT ( voice n )`,
  `SETPATCH ( voice c-addr )` (26 bytes, the ROM's patch format: Logo's
  `SETINSTRUMENT voice [list]`), `SETWOBBLE ( speed wave )` (0 saw, 1
  square, 2 triangle, 3 random), `SETVIBRATO SETTREMOLO ( voice depth
  )`, `SOUND-CHECKSUM` for tests. A pitch is hertz, as in Logo, or
  `MIDI ( n -- pitch )`, a MIDI note number (60 middle C), exact on
  every voice; Logo's note names (`"c4`) aren't parsed. The 60 Hz
  tasks (forth/src/vstasks.s, on x16-kit/vsync) go in with the first
  sound word that needs them, and at the end every sound is stopped and
  the KERNAL's interrupt handler put back. Not yet: Logo's own-instrument
  `INSTRUMENT [list]` (`24 c-addr SETPATCH` does it for PLAY's voice).
- **The mouse and joysticks** (bank 6, sys6.c) over x16-kit/input, the
  code X16 Logo reads them with: `MOUSEPOS CLICKPOS ( -- x y )` in the
  screen's pixels (Logo's are turtle coordinates), `BUTTON? ( -- flag
  )`, `BUTTON ( -- n )` (the last press: 1 left, 2 right, 3 middle, 0 if
  none since the last BUTTON), `JOYSTICK ( n -- buttons )` (bit 0
  right, 1 left, 2 down, 3 up, 4 start, 5 select, 6 Y, 7 B, 8 R, 9 L, 10
  X, 11 A; 0 if none), `JOYSTICK? ( n -- flag )`. The first mouse word
  turns the pointer on; its range follows LORES, HIRES and TEXTSCREEN;
  at the end it is hidden. The bits have Forth-style names (Tim, 2026-12-28):
  `JOY-RIGHT JOY-LEFT JOY-DOWN JOY-UP JOY-START JOY-SELECT JOY-Y JOY-B
  JOY-R JOY-L JOY-X JOY-A` (1 to 2048), constants made at start-up from
  names kept in bank 6 after the X16 words' (each 1 << its place), so
  bank 2 pays only for the loop (43 bytes).
- **The turtle** (bank 11, sys11.c) over x16-kit/turtle, the engine
  X16 Logo draws with, so the same drawing gives the same picture
  (checksum) in both: `FORWARD FD BACK BK RIGHT RT LEFT LT ( n )`,
  `HOME`, `SETXY ( x y )`, `SETX SETY SETHEADING SETH ( n )`, `XCOR YCOR
  HEADING ( -- n )`, `POS ( -- x y )`, `PENUP PU PENDOWN PD PENDOWN?`,
  `SETPENCOLOR SETPC ( colour )`, `PENCOLOR`, `PENPAINT PENERASE
  PENREVERSE`, `SHOWTURTLE ST HIDETURTLE HT SHOWN?`, `CLEARSCREEN CS`,
  `WRAP WINDOW FENCE`, `TOWARDS DISTANCE ( x y -- n )`. Whole steps and
  degrees on the stack (Tim's choice), the engine keeping its 16.16
  fractions, so a circle of 360 `1 FD 1 RT` closes. TOWARDS is a binary
  search on the engine's exact sines, DISTANCE an integer square root
  (Logo's use floats). The first turtle word turns on 320x240 graphics
  if they aren't on, loads the turtle's images (bank 12) and shows it at
  home, without clearing the screen; LORES, HIRES and SETRES send it home
  at the new size, TEXTSCREEN hides it. A move FENCE (or the 8191-step
  limit) refuses is "Turtle out of bounds" (error 31). `FLOOD` is Logo's
  FILL (the region the turtle is in, in its pen colour): FILL is Core's
  memory word, which a turtle FILL hid (core.fs caught it). `FILLAT ( x
  y colour )` (bank 6, with SETPIXEL) floods from any pixel. Both are
  x16-kit/gfx's gfx_flood, with its default arrays (256 pixels waiting,
  256 runs). `SETSHAPE SETSH ( s )` (0 the turtle, 1-32 shapes of the
  program's own, 33 the triangle), `SHAPE ( -- s )`, `PUTSH GETSH ( addr
  s )` (shape s as 256 bytes in data space: 16 rows of 16 colours, 0
  transparent; Logo's take lists). Banks 13, 15 and 16, 2026-12-29:
  `LABEL ( addr u )` (the text at the turtle, its bottom left corner, in
  the pen colour: x16-kit/gfx's gfx_text, Logo's font); `FILLED (
  colour xt )` (runs xt, then fills the shape the turtle's moves made,
  even-odd, and outlines it in the pen colour: Tim's form of Logo's
  FILLED colour [instructions]; x16-kit/gfx's gfx_poly, its points
  taken newest first as Logo keeps them, so the same drawing gives
  Logo's pixels); `TELL ( n )`, `WHO ( -- n )` (turtles 1-32, turtle n
  as sprite n: x16-kit/turtle's stored turtles); and turtles that move
  by themselves (Tim: with trails; one edge mode with the sprites):
  `SETSPEED ( n )` (steps a second along the heading; turning turns the
  motion), `SETVELOCITY ( vx vy )` (steps a second right and up, whatever
  the heading), `SPEED ( -- n )`, `VELOCITY ( -- vx vy )`, 0 still, up
  to 7620; `SETTRAIL ( n )` (Tim: what a moving turtle leaves with its
  pen down: 0 a line, as it starts, 1-255 a dot every n frames, so the
  gaps show its speed: Logo's SETTRAIL [dots n]; the task keeps the
  counts and a ring of 32 dots, resident, and a full ring drops a dot). A moving turtle is slot n - 1 of the sprite motion (its
  sprite's top left, y down); the engine's hooks keep the two in step
  (its place before a word reads it, after a move, the pen, a turn).
  With the pen down the task notes its trail as due and Forth draws it
  (a line from where it was last drawn, carried across WRAP's edges)
  at the start of each turtle word, before each prompt, and while MS and
  KEY wait. WRAP, WINDOW and FENCE set the moving sprites' edge mode too
  (whole-sprite: a fenced turtle stops with its sprite still on the
  screen); SPRITE-WRAP ... set it for both.
- **Sprites** (bank 16, sys16.c, and bank 9, sprite9.c) over
  x16-kit/sprite: sprites by number, 0-127 (0 the mouse pointer's, 1
  the turtle's once a turtle word has run), placed by their top-left
  pixel. `SPRITE-LOAD ( addr u -- image )` copies images from data space
  into 16 KB of VRAM ($14400-$183FF, where Logo has its editor's screen;
  64 16x16 images of 256 colours); "No room for sprite images" (error
  32) past that; `SPRITE-RESET` hides every sprite but the turtle's,
  stops them and gives the VRAM back. `SPRITE ( image w h n )` shows an
  image of w x h pixels (8, 16, 32, 64), 256 colours, in front, where
  the sprite was; then one thing at a time: `SPRITE-IMAGE ( image n )`,
  `SPRITE-BPP ( 4|8 n )`, `SPRITE-SIZE ( w h n )`, `SPRITE-DEPTH ( 0-3 n
  )`, `SPRITE-SHOW SPRITE-HIDE ( n )`, `SPRITE-FLIP ( 0-3 n )`,
  `SPRITE-PALETTE ( 0-15 n )`, `SPRITE-MASK ( 0-15 n )`, `SPRITE-AT ( x
  y n )`, `SPRITE-POS ( n -- x y )` (-64 to 959). Collisions:
  `SPRITE-HITS ( -- mask )` (VERA's: the masks whose pixels met since
  last asked), `SPRITE-OVERLAP? ( a b -- flag )` and `SPRITE-HIT ( n --
  m )` (by boxes; 0 if none). Motion, sprites 1-32: `SPRITE-VELOCITY (
  vx vy n )` in pixels a second (up to 7620; 0 0 stops), `SPRITE-VELOCITY@
  ( n -- vx vy )`, the edges for all of them `SPRITE-WRAP` (the start:
  on at the other side once wholly off), `SPRITE-WINDOW` (anywhere; stop
  past 8191), `SPRITE-FENCE` (stop with the whole sprite on),
  `SPRITE-BOUNCE` (turn round off an edge), `SPRITE-STOPPED? ( n -- flag
  )`, `SPRITE-BOUNCED? ( n -- flag )` (since last asked). The screen the
  moving sprites see follows LORES (320x240), HIRES and TEXTSCREEN
  (640x480). The first sprite word turns sprites on; motion, masks and
  SPRITE-HITS install the 60 Hz tasks (VERA's collisions and the motion,
  both in bank 13).
- **The console** (Tim, 2026-12-29: Logo's console and its modern line
  editor, not the KERNAL's screen editor): x16-kit/console draws Forth's
  text and reads its lines (fcon.c). The prompt's line is edited in
  place (Left Right Home End, Ctrl+A Ctrl+E, Backspace Del), Up and Down
  bring back the last 32 lines (kept in bank 35), STOP abandons a line;
  while it waits, moving turtles' trails are drawn. ACCEPT edits the
  same way. Text alone is 80 x 60 (the start, TEXTSCREEN); LORES puts it
  in a strip of 5 rows of 40 under the picture, HIRES 10 rows of 80;
  `SPLITSCREEN` and `FULLSCREEN` (the picture alone; the strip back at
  the next prompt) as Logo's. Every character printed goes through
  fcon.c's f_putc: a CR a new line, PAGE ($93) clears the text, other
  control codes are dropped. The test build reads TEST.IN as before and
  also prints through the KERNAL's CHROUT, so the tests see the same
  output (but for the KERNAL colour codes TEXTSCREEN, LORES and HIRES
  printed before, which are gone). At BYE the KERNAL's screen comes
  back, cleared.
- **Graphics, the fast parts** (bank 13, gfx13.c; Tim, 2026-12-29:
  x16-kit/gfx's routines as words, each one call into the kit, so
  nothing common is slowed): `SETXOR ( flag )` (SETPIXEL and LINE XOR
  their colour while it is true: a line drawn twice takes itself away;
  the turtle's PENREVERSE is its own), `FILLRECT ( x1 y1 x2 y2 colour
  )` (a filled rectangle, corners inclusive, a run of pixels a row:
  gfx_rect), `LABELAT ( addr u x y colour )` (text in the X16's font,
  its bottom left at x y, no turtle: gfx_text), `FILLPOLY ( addr n
  colour )` (n points, x y cell pairs in memory, at most 128, filled
  even-odd, no outline: gfx_poly). The rectangle, text and polygon are
  never XORed. `forth/tests/graphics2.fs` checks each against another
  way to the same pixels.
- **The file system** (bank 17, dos17.c, over x16-kit/dos; Tim,
  2026-12-29: Logo's listings, a CD, DOS commands for the rest): `DIR`
  (the folders, each with a /, then the files, each sorted, one a
  line), `FILES`, `DIRS`; `DIR" pattern"` (? any one character, * ends
  the pattern; it may start with a folder: `DIR" LIB/B?.FS"`); `CD name`
  (`CD ..` up, `CD //` the top; "No such file" if there is none);
  `DOS" command"` (any CMDR-DOS command); `DOS-STATUS ( -- n )` (the
  answer to the last command: 0 OK, 1 files erased, 20 and up an error;
  with none since, the drive's status now), `DOS-MESSAGE ( -- addr u )`
  (it in full). DIR" and DOS" work in definitions too; the words under
  them take strings: `(DIR) DOS (CD) ( addr u -- )`. Folders are made
  and removed with DOS commands for now: `DOS" MD:GAMES"`, `DOS"
  RD:GAMES"` (empty first), as are erasing (`DOS" S:OLD.FS"`; also
  Forth's DELETE-FILE), renaming (`DOS" R:NEW.FS=OLD.FS"`; RENAME-FILE)
  and copying (`DOS" C:COPY.FS=OLD.FS"`). x16emu's PC folder erases only
  the first match of `S:` with a pattern. A listing's names are packed
  in banks from the allocator and heapsorted: up to 4,096 of them (40
  characters each at most), with a last line "(and n more)" past that.
- **EDIT** (Tim, 2026-12-29: files; the function keys DEFER words; the
  editor's map where X16 Logo's is): `EDIT name` opens the file (a new
  one if there is none) in x16-kit/edit, X16 Logo's full-screen editor
  (80x60, nano-style keys: F2 save and leave, F10 or Esc leave without
  saving, F3 F4 F5 cut, copy and paste lines, F6 find; its README has
  them all). F1 F7 F8 F9 put the editor's screen away and run the DEFER
  words `EDIT-F1 EDIT-F7 EDIT-F8 EDIT-F9`, then the editor comes back
  where it was, unless the word ran `EDIT-DONE`. Their first actions:
  F1 the keys, F7 "no use yet", F8 saves, leaves and INCLUDEs the file,
  F9 asks for a name and saves under it; `IS` replaces them, as Logo's
  EDIT.Fn procedures can be. For such words: `EDIT-SAVE`, `EDIT-DONE`,
  `EDIT-FILE ( -- addr u )`, `EDIT-RENAME ( addr u )`, `EDIT-MESSAGE (
  addr u )` (on the status line when it comes back), `EDIT-LINE ( -- n
  )`. EDIT itself is a line of Forth compiled at start-up (bank 9) over
  `(EDIT-OPEN) (EDIT-RUN) (EDIT-DONE?)`; the texts the first actions
  show are C's, so EDIT takes no data space. The text is 32 KB (5 banks
  from the allocator, at the first EDIT); the editor's screen uses VRAM
  $14400-$183FF, as Logo's, so Forth's sprite images there go to 2 more
  banks from the allocator while it is up.
- **HELP** (Tim, 2026-12-30: a Forth reference and HELP, as Logo's):
  `HELP name`, `HELP` (the groups), `HELP n` (a group's words), from
  docs/forth-reference (every user word: 292 entries, 481 names) through
  `tools/make_help.py --forth` into forth/help/FHELP.TXT and FHELP.IDX
  (Logo's HELP.TXT/HELP.IDX format; forth/build.sh copies them beside
  FORTH.PRG). HELP is Forth, a prelude in bank 18 (edit18.c
  help_prelude, FORTH.PRG only): it opens the index, reads line 1's
  offset for the name's first letter, REPOSITION-FILEs there, reads
  name and offset lines until the next letter's, then seeks into the
  text (a double offset: it passes 64 KB) and TYPEs the entry's lines
  (one ending in a space runs on: a paragraph). Its variables and
  buffers are the free data space past HERE (300 bytes, checked), so it
  keeps only its messages' 64 bytes of data space; its code fills the
  first code bank, so a program's words start in the next (about 1.2 KB
  of the 55 KB of code room; no cost in speed, every code bank has the
  kernel). forth/tests/does.fs now compares DOES>'s two banks rather
  than taking the first as 0; facility.fs's DUMP address moved 64
  bytes. Later the same day (Tim): MORE, F1, and HELP tidying up.
  MORE ( -- ) is x16-kit/console's pager (con_more_start), Logo's,
  which every character already went through: it pages until the next
  prompt (fmain.c ends it there, and at each line of a test), an error
  message isn't paged (on_error ends it), and Q at its question makes
  f_putc set f_lim as the STOP key does, so the word stops ("Stopped").
  HELP turns it on. In the test build its keys come from TEST.IN
  (console_config.h CON_GETIN), as EDIT's do: forth/tests/more.fs. HELP
  runs inside CATCH with (hf) 0 but while a file is open, so an error or
  a stop closes its file before passing on; THROW -2 now repeats the
  last ABORT"'s message (Forth 2012; it said "THROW -2 not caught"). F1
  in EDIT: EDIT-WORD ( -- addr u ) (bank 18: the cursor's line read back
  with ED_OP_READLINE, the word round its column into PAD) and HELP on
  it inside CATCH, so the editor and its text survive a failure; then
  (EDIT-BACK) says "A key: back to the text" and clears the screen; on
  no word, the keys. Bank 18 6,049 of 8,188 bytes.
  Inside Logo (Tim, 2026-12-30: "FORTHHELP is the best way to go",
  Logo with Forth only): Logo reads FORTH.PRG's help files itself, so
  Forth runs no HELP code (no preludes inside Logo, no code-bank room
  or start-up time spent). FORTHHELP (lib/FORTHLIB/FORTHHELP.LG) and
  HELP share LIB.HELP.LG, the finder HELP.LG had; make LOGO_FORTH=1
  puts FORTHHELP.LG, FHELP.TXT and FHELP.IDX in LOGOLIB (the Makefile's
  FORTH_LIB_FILES). Not HELP falling through: 170 names are in both
  references (IF, FD, TONE, HELP ...). EDIT.F1 on a .FS file in
  EDITFILE gives FORTHHELP, words split at spaces only.
  tests/logoforth/forthhelp.lg.
- **Songs** (bank 9, sys9.c; the player in bank 10) over x16-kit/song,
  with Logo's notation read by parsing words (Tim's choice):

  ```forth
  pattern verse
    1 track: c4 - e4 - g4 - e4 -
    17 track: c3 . . . g2 - - -
    kit track: kick - snare - kick kick+hat snare/40 -
  end-pattern
  s" verse chorus" loopsong  140 settempo
  ```

  `PATTERN name` ... `END-PATTERN`; `voice TRACK:` reads the rest of the
  line as steps (`KIT` is 25, the drum kit's track); a step is a note
  name (`c4`, `f+3`, `b-5`, octave 4 if left out) or hertz, `-` to hold,
  `.` to let go, `/volume` (0-63) after a note for a softer one; a kit
  step is drums by name joined by `+`. The tracks go into data space
  above `HERE` (not taken) until `END-PATTERN` hands them to the kit.
  Then `PLAYSONG LOOPSONG ( c-addr u )` (the names in a string),
  `STOPSONG SONG? SETTEMPO MUTE UNMUTE NEXTPATTERN CURRENTPATTERN
  BEATNUMBER FADE ERASEPATTERN ERASEPATTERNS`, `DRUM name ( -- n )` and
  `SETDRUM ( drum voice pitch )` (voice 0: the ROM's drum again). A
  mistake in a pattern gives "Mistake in a pattern, or too many, or no
  room" (error 30, THROW code -21), a bad step its own name.
- **No silent failures:**
  - **Return stack:** checked at each `RECURSE`, `EXECUTE` and far call.
    It gives "Return stack full (calls nested too deep)".
  - **Data stack:** checked at each loop's back edge, and after each
    word typed at the prompt. It gives "Stack full" or "Stack empty".
  - **Division by zero and DO nesting** are checked as well.

The prototype has about 100 words: the stack, arithmetic, comparison
and memory words, `: ; IF ELSE THEN BEGIN UNTIL AGAIN WHILE REPEAT DO
?DO LOOP +LOOP LEAVE UNLOOP EXIT RECURSE`, `VARIABLE CONSTANT CREATE
DOES> >BODY ALLOT , C, HERE ' ['] EXECUTE IMMEDIATE LITERAL POSTPONE
COMPILE, [IF] [ELSE] [THEN] CATCH THROW ABORT" CASE OF ENDOF ENDCASE
:NONAME VALUE TO DEFER IS ACTION-OF DEFER! DEFER@ C" COUNT 0> U>`, `UM*
UM/MOD /MOD M+ D.`, `<# # #S #> HOLD HOLDS SIGN . U. .R U.R .S`, `SM/REM FM/MOD M* */ */MOD
S>D MAX MIN LSHIFT RSHIFT 2SWAP 2OVER 2@ 2! CELL+ CHAR+ CHARS ALIGN
ALIGNED BL TRUE FALSE FILL ERASE MOVE STATE >IN SOURCE WORD FIND >NUMBER
KEY ACCEPT QUIT ENVIRONMENT?`, `2>R 2R> 2R@ WITHIN PICK ROLL PAD UNUSED
PARSE PARSE-NAME SOURCE-ID REFILL SAVE-INPUT RESTORE-INPUT S\" BUFFER:
MARKER [COMPILE]`, `D+ D- DNEGATE DABS D2* D2/ D0< D0= D= D< DU< D>S DMAX
DMIN 2ROT D.R M*/ 2CONSTANT 2VARIABLE 2LITERAL 2VALUE`, `/STRING -TRAILING
BLANK CMOVE CMOVE> COMPARE SEARCH SLITERAL REPLACES SUBSTITUTE
UNESCAPE`, `BEGIN-STRUCTURE END-STRUCTURE +FIELD FIELD: CFIELD: AT-XY PAGE
KEY? EKEY EKEY? EKEY>CHAR EMIT? MS TIME&DATE`, `? DUMP [DEFINED]
[UNDEFINED] AHEAD CS-PICK CS-ROLL SYNONYM N>R NR>`, the File Access
words, `CR
EMIT TYPE ." .( S" EVALUATE`, `BASE
DECIMAL HEX`, and `$ # % 'c'` numbers, and the graphics and sound words
above. It doesn't have the turtle or the editor yet.

## Measured (x16emu at real speed, 512 KB, 2026-12-27)

Forth runs each program many times; the table gives the time for one
run. The Logo times are tests/bench's baseline. "Before" is the first
prototype, "with the peephole" the same after the peephole was added;
every figure was run twice.

| Program | Logo | Forth before | with the peephole | Faster than Logo |
|---|---|---|---|---|
| `fib 15` (1,973 calls) | 3.28 s | 51 ms | 39 ms | 84× |
| sum 1 to 1000 in a counted loop (`forloop`) | 1.33 s | 17.5 ms | 17.5 ms | 76× |
| `while` loop with two variables, 1,000 times (`whileloop`) | 2.16 s | 66 ms | 51 ms | 42× |
| recursion, per call (`deeprec`) | 1.7 ms | about 20 µs | about 18 µs | about 90× |

- **The data bank's cost:** before the peephole, a loop that used
  variables ran about 33% slower with them in the data bank than in
  ordinary RAM (66 ms against 50 ms). With the fused access the
  data-bank version (51 ms) is as fast as the old ordinary-RAM one.
  Standalone FORTH.PRG could still keep data space in ordinary RAM;
  inside Logo there is no room for that, so it will use the data bank.
- **`forloop` didn't change:** its loop has no variables or tests.
  `deeprec`'s 0.15-0.19 s total is too short to measure the small gain
  reliably.
- **The return stack limits recursion depth:** 88 calls deep in
  FORTH.PRG. Logo's `deeprec` recurses 1,000 deep, which no Forth using
  the 6502's own stack can do. A definition that ends by calling itself
  is no longer limited, since that call is now a jump
  (`1000 down` works in the test).
- **Inside Logo:** measured with a temporary probe in a Logo primitive,
  the 6502 stack pointer is $D2 (210) when a primitive runs, the same at
  the top level, in procedures nested 3 deep, in `REPEAT` and `MAP`,
  and in a procedure 200 calls deep: Logo's evaluator doesn't recurse
  on that stack. Allowing about 15 bytes for the call into Forth, and
  keeping the 56 bytes Logo's tests leave for interrupts, Forth inside
  Logo would have about 140 bytes: roughly 65-70 calls deep.
- **Sizes:** the kernel is 1,043 bytes; banks 1 and 2 hold about 6.0 KB
  and 2.6 KB of C. The resident part, with 8 KB of word headers, ended
  at $3A2F; after phase 2 step 2 moved them to bank 13 it ends at $1DBE.

## Next

- **Phase 1 is done** (2026-12-27): the peephole, and the depth inside
  Logo, above. `make forth-test` builds the test version and runs
  `forth/tests/` in the emulator; it isn't part of `make test`, which
  runs on the host only. `make forth-run` builds the ordinary version
  and starts it in the emulator, to type at.
- **Phase 2, step 1, the bank split (done 2026-12-27):** bank 1 was
  nearly full (7,934 of 8,188 bytes) after the peephole's 1.9 KB of C.
  The words that don't compile or parse moved to a new bank 3, the
  kernel to bank 4 and data space to bank 12. Bank 1 now holds 7,023
  bytes, bank 2 2,753, bank 3 1,711. New words that only use the stacks
  and memory go in bank 3.
- **Phase 2, step 2, the headers out of resident RAM (done
  2026-12-28):** the headers moved to bank 13 (above). Resident RAM ends
  at $1DBE (was $3B27 before this step): 7.5 KB more for the C stack,
  and the room Forth inside Logo needs. The table holds 512 words (was
  480) and 4,092 bytes of names. Bank 1 went down to 6,825 bytes, bank
  2 to 2,650. `forth/tests/headers.fs` tests case, the newest
  definition winning, `IMMEDIATE`, `'`, 31- and 32-character names, a
  definition taken back after an error, and a full table.
- **Phase 2, `DOES>` and `>BODY` (2026-12-28):** above.
  `forth/tests/does.fs` has the classic defining words, words with their
  own data, a DOES> word compiled and run by `EXECUTE`, `>BODY`, the
  errors, and a defining word in one code bank making a word in the
  next (the far call). A first version in C (a patched literal, then
  `(does)` in bank 1) took 750 bytes of bank 1; with `r_does` bank 1
  grew 25 bytes (6,850) and bank 3 885 (2,599: `do_does`, `>BODY`).
- **Phase 2, `S"` and `EVALUATE` (2026-12-28):** above, with
  `forth/tests/strings.fs`. Also fixed: `."` and `.(` printed the blank
  after the word. And `push`, `pop` and `data_take` (main.c) are now
  kept out of line: link-time optimisation had copied them into every
  caller in banks 1-3. That took bank 1 from 7,555 to 6,801 bytes and
  bank 3 from 2,599 to 1,458, for 218 resident bytes; only words written
  in C call them, never compiled code. Inside Logo, each nested
  `EVALUATE` costs 160 bytes of a C stack that has about 3.4 KB room:
  to keep in mind for phase 4.
- **Phase 2, `POSTPONE`, `COMPILE,`, `[IF] [ELSE] [THEN]`
  (2026-12-28):** above, with `forth/tests/postpone.fs`. Bank 1 grew 370
  bytes, to 7,171 (1,017 free). headers.fs now fills the table from a
  loop through `EVALUATE`, so it gives "Too many words" once however
  many words there are.
- **Phase 2, `CATCH` and `THROW` (2026-12-28):** above, with
  `forth/tests/catch.fs`. Bank 1 grew 19 bytes (7,190), bank 2 77, bank
  3 28; the resident part 195 (it ends at $2140).
- **Phase 2, pictured numbers and `ABORT"` (2026-12-28):** above, with
  `forth/tests/numbers.fs` and more of `catch.fs`. `.S` no longer
  prints `<2 >`. Bank 1 7,200, bank 2 2,971, bank 3 2,496; resident
  RAM ends at $2183.
- **Phase 2, the fourth system bank (2026-12-28, Tim's choice):** bank
  1 had 1,017 bytes left, too few for the rest of Core Ext. The words
  that define words or parse strings moved to a new bank 4 (above);
  the kernel and code banks moved up one (5-12), data space to 13, the
  headers to 14. Bank 1 7,200 -> 5,712 bytes (2,476 free), bank 4 1,570;
  resident RAM 129 bytes more (nine stubs and `far_tramp`), ending at
  $2204. The other way, making the parsing resident and moving the
  parse-only words to bank 3, would have cost about 240 resident bytes
  for less room. New compiling words go in bank 4 unless they need bank
  1's control-structure stack or peephole; `CASE` belongs in bank 1.
  Also fixed: typed at the keyboard (not with `-prg`, but after
  `LOAD"FORTH.PRG"`), every line came back empty, as `read_line` read
  READST, which still held LOAD's end-of-file; it now reads it only for
  the test file. Found by typing into x16emu with `-bas`.
- **Phase 2, Core Ext words (2026-12-28):** above, with
  `forth/tests/coreext.fs` (with a DEFER and a VALUE used from the next
  code bank, and a DEFER set to a word there). Bank 1 5,992, bank 2
  4,838 (the name arrays), bank 3 3,021, bank 4 2,519; resident RAM
  ends at $1E52.
- **Phase 2, the rest of Core (2026-12-28):** every Forth 2012 Core
  word is now in, with `forth/tests/core.fs` (SM/REM and FM/MOD at
  every sign, overlapping MOVE both ways, STATE, >IN, WORD, FIND,
  >NUMBER, QUIT). Bank 1 6,183, bank 2 5,754, bank 3 4,582, kernel
  1,419; resident RAM ends at $1E71.
- **Phase 2, the rest of Core Ext (2026-12-28):** with Core, every
  Forth 2012 Core and Core Extensions word is in, with
  `forth/tests/coreext2.fs`; REFILL was also checked by typing into
  x16emu. Two things the compiler did on its own cost resident bytes and
  were undone: ROLL's loop became a call to `memmove` (149 bytes; the
  cells are `volatile` now), and indexing bank 2's 19-byte table entries
  linked `__mulhi3` (50; walked with a pointer now). Bank 1 6,183, bank 2
  6,318, bank 3 5,950, bank 4 3,608, kernel 1,532; resident RAM ends at
  $1EC4.
- **Phase 2, the Forth 2012 test suite (2026-12-28):** passes with no
  errors: Core 0, Core Ext 0, prelimtest's 57 all passed, coreplustest
  and the checks read by eye right. Fixed on the way: a negative
  `ALLOT` gives space back (it said "Data space full"); WHILE and
  REPEAT as Forth 2012 has them (`BEGIN ... WHILE ... WHILE ... REPEAT
  ... ELSE ... THEN`, and a REPEAT closing an IF from outside the loop:
  before, REPEAT had to pair with a WHILE); `SOURCE` and `PARSE` inside
  `EVALUATE` give addresses in the string itself; the headers split
  over two banks for 1,000 words (the suite defines about 370 on top of
  our 240). core.fs has a test for each.
- **Phase 2, the Double-Number word set (2026-12-28):** above, with
  `forth/tests/double.fs`; the suite's doubletest.fth and
  exceptiontest.fth now run too, with no errors (Core, Core Ext,
  Double, Exception all 0). doubletest found `M*/` refusing a result of
  -2^31. Bank 2 6,879, bank 3 6,909 (1.3 KB free in each), bank 4
  4,202, kernel 1,952; resident RAM ends at $1E5A.
- **Phase 2, the String word set (2026-12-28):** above, with more of
  `forth/tests/strings.fs`; the suite runs stringtest.fth too, and all
  five word sets have no errors. The suite found REPLACES's names
  compared with their case. Bank 4 is now 7,219 bytes (969 free):
  keeping its string helpers out of line made it 450 bytes bigger, not
  smaller, so they stay inlined. Next in bank 4 needs room found first.
- **Phase 2, the File Access word set (2026-12-28, Tim: a fifth system
  bank):** above, with `forth/tests/files.fs` (on the emulated card;
  every file it makes it deletes). The suite now loads its own files
  with INCLUDED, as runtests.fth does, and runs filetest.fth (with its
  two helper files): Core, Core Ext, Double, Exception, File Access and
  String all 0 errors. On the way: bank 2's name tables were packed
  (one string, not 16-byte arrays: 2.5 KB back), file writes use CIOUT
  (CHROUT is echoed by x16emu's -echo), and the suite found READ-LINE
  with no room, the end of `,S,M` files, RESIZE-FILE, multi-line `(`,
  and SAVE-INPUT across lines. Bank 1 6,324, bank 2 7,021, bank 3
  7,233, bank 4 7,248, bank 5 7,347, kernel 1,981; resident RAM ends at
  $1FA1.
- **Phase 2, Facility and the cheap Tools words (2026-12-28, Tim's
  choice):** above, with `forth/tests/facility.fs`; the suite runs
  facilitytest.fth and toolstest.fth too, and all eight word sets it
  checks have no errors. Bank 2's word numbers moved to 48-63, as bank
  1 needed more than 32. Bank 1 6,726, bank 2 7,638, bank 3 7,339, bank
  4 7,376, bank 5 7,309, kernel 2,102; resident RAM ends at $202F.
- **Phase 3 begins: graphics over x16-kit/gfx (2026-12-28, Tim's
  choice: proper modules first).** Logo's graphics became the kit's
  (MODULES.md item 5), then bank 6's graphics words above, with
  `forth/tests/graphics.fs`: its two pictures' checksums are those the
  kit gives on a PC for the same drawing (2571075661, 2851138232), and
  both modes were looked at in x16emu. Banks renumbered: system 1-6, gfx
  7-8, kernel and code 9-16, data 17, headers 18-19; FORTH.BNK holds
  1-9. Bank 6 1,470, bank 7 689, bank 8 2,698; resident RAM ends at
  $2232.
- **Phase 3: sound over x16-kit/psg and x16-kit/fm (2026-12-28).** The
  sound words above, with `forth/tests/sound.fs`, whose checksum
  (1561005543) is what X16 Logo gives on a PC for the same sounds (its
  twin, `forth/tests/sound.lg`); heard in a WAV from x16emu too. The X16
  words got their own numbers (`f_x16`), freeing 224-255 for bank 5.
  gfx's 640x480 moved from bank 8 to 7, beside psg; fm is bank 8's.
  BGPLAY's notation reader moved from Logo into x16-kit/fm
  (`fm_bg_text`), so both play it with the same code. Found on the way:
  sys7.c's and sys8.c's equal pitch tables were merged by LTO into
  bank 8's (each now has a named section, as Logo's pitch.inc). Bank 2
  7,848, bank 6 1,834, bank 7 7,455, bank 8 6,139; resident RAM ends at
  $24D3. The Forth 2012 suite: still no errors.
- **Phase 3: songs over x16-kit/song (2026-12-28).** The song words
  above, with `forth/tests/songs.fs`; a tune heard in an x16emu WAV,
  each note's pitch and length exact. The banks moved again for room:
  graphics and all of gfx in 6, the sound engines alone in 7 (the
  drum kit must start notes on both kinds of voice), the sound words in
  8, the song words in 9, the player and store in 10, the kernel in 11,
  data 19, headers 20-21; FORTH.BNK holds 1-11. Logo's drum names moved
  into the kit (song_drum). Bank 6 5,408, 7 4,878, 8 6,500, 9 5,568,
  10 4,133; 56 FAR stubs; resident RAM ends at $264D.
- **Phase 3: the mouse and joysticks over x16-kit/input (2026-12-28,
  Tim: before the turtle).** The words above, with
  `forth/tests/input.fs`. Bank 2 7,962, bank 6 6,259; resident RAM ends
  at $270E.
- **Phase 3: the turtle over x16-kit/turtle (2026-12-29, Tim's plan:
  the engine, the sprite, then these words).** The words above, with
  `forth/tests/turtle.fs`, whose seven pictures' checksums are X16
  Logo's for the same drawings on a PC (`forth/tests/turtle.lg`); the
  turtle's sprite seen in x16emu. Two new banks: 11 (the words and the
  engine; the engine's lines in bank 7, through a FAR stub, as bank 11
  would have been 245 bytes over) and 12 (the images, packed into
  FORTH.BNK); the kernel moved to 13, data to 21, headers to 22-23. An
  empty bank 12 in the linker script broke the overlay's load addresses:
  it has no section there. Bank 6 7,251 (the turtle words' names), 7
  6,926, 11 6,462; resident RAM ends at $2A24. The 2012 suite: no
  errors.
- **Phase 3: FLOOD and FILLAT (turtle step 4, 2026-12-29).** Logo's
  flood fill became x16-kit/gfx's gfx_flood; Forth's FLOOD (not FILL:
  that is Core's) and FILLAT, whose pictures have Logo's checksums
  (turtle.lg). gfx's fill helpers and their 640x480 halves, unused until
  now, came in with it: bank 6 was 2.4 KB over, so 640x480 moved to a new
  bank 13 and the kernel to 14 (data 22, headers 23-24; FORTH.BNK holds
  1-14). Bank 6 6,716, 11 6,710, 13 3,889; resident RAM ends at $3486
  (the flood's arrays, 2.5 KB).
- **Phase 3: sprites over x16-kit/sprite (sprite step 4, 2026-12-29;
  Tim: a full sprite module, motion now).** The words above, and the
  turtle's SETSHAPE SHAPE PUTSH GETSH, with `forth/tests/sprites.fs`
  (images loaded, set and read back, collisions by boxes and VERA's,
  velocities read back, FENCE's stop, BOUNCE's turn, WINDOW's limit,
  the errors, shapes round-tripped). For Forth the kit's motion gained
  sized slots (the edges keep or take the whole sprite) and the table's
  section setting. Bank 13 (gfx's 640x480) was 2.4 KB over with all the
  words: the motion's C, table and task stayed there, with the words
  that move sprites, and the others went to bank 9, behind one FAR stub;
  32-bit divisions turned into shifts. Bank 9 6,929, 11 7,013, 13 7,998;
  resident RAM ends at $3729 (x16-kit/sprite's own code, resident, now
  used: 700 bytes). 20 tests at 2 MB and 512 KB; the 2012 suite: no
  errors.
- **Phase 3: EDIT over x16-kit/edit (2026-12-29).** X16 Logo's editor
  became x16-kit/edit (Logo builds from it, every test as before,
  resident RAM 57 bytes smaller); Forth's EDIT above, with
  `forth/tests/edit.fs` (made by `make_edit_test.py`: its keys are raw
  key codes between the lines, which the test build's editor reads from
  TEST.IN): a new file typed and saved, F8's save and INCLUDE, F10
  throwing changes away, F7's message, a word of one's own on F9, F9's
  save as, a name too long. The editor needed a bank of its own: it is
  14, the kernel 15, code banks 15-22, data 23, headers 24-25 (FORTH.BNK
  holds 1-15). Built with -Os the editor was 800 bytes over; it is now
  built for size whatever the program's -O (Logo's -Oz build is the
  same). Bank 8 7,763, 9 7,717, 14 7,099; resident RAM ends at $393E.
  21 tests at 2 MB and 512 KB; the 2012 suite: no errors.
- **Phase 3: the turtles and graphics finished (2026-12-29).** LABEL's
  text and FILLED's fill moved from Logo into x16-kit/gfx (gfx_text,
  gfx_poly; Logo builds from them, every picture's checksum as before,
  bank 13 69 bytes more); Forth's LABEL FILLED TELL WHO and moving
  turtles above. `forth/tests/turtle2.fs`: a square and a star filled
  (even-odd), two labels, a triangle filled across WRAP's edges, two
  turtles told: every checksum Logo's (`turtle2.lg`); the first try
  differed for the star and the triangle, as Forth's points ran oldest
  first and an edge's crossings, and a slanted line, are worked out from
  its first end. `forth/tests/tmove.fs`: a turtle fenced at 10 pixels a
  frame stops in one place, and its trail (drawn as SPEED is asked, or
  while MS waits) has Logo's checksum for the same line (`tmove.lg`);
  SETSPEED turning with the turtle, SETVELOCITY not; a second turtle
  moving while the first stays. The first run hung: FENCE, set before
  the motion had started, wasn't its edge mode (the motion now takes
  the turtle's mode as it starts). Three new banks' worth of moving:
  x16-kit/gfx's fill side to a new bank 15 (bank 6 had no room for the
  font), the sprite words and motion from 13 to a new 16 (13 is the
  640x480 graphics and the turtle words 11 had no room for), the kernel
  to 17 (data 25, headers 26-27, EDIT's banks 28-34; FORTH.BNK holds
  1-17). The hooks test one resident byte (the current turtle moving or
  following), as a 32-bit mask in each would have been 500 bytes. Bank
  11 7,170, 13 6,552, 15 7,805, 16 7,906, 17 2,114; resident RAM ends at
  $430B (FILLED's points and the polygon's arrays, 1.3 KB; the moving
  turtles' set velocities). 23 tests at 2 MB and 512 KB; the 2012 suite:
  no errors. Then SETTRAIL's dots (tmove.fs: a fenced turtle's dots
  every 5 frames are the pixels SETPIXEL puts at 50-step gaps); bank 16
  had 5 bytes left with them, so the trails' places and colours went
  resident: bank 16 8,023, resident RAM ends at $448F. EDIT's F1 help:
  tried by Tim on 2026-12-29, works.
- **Phase 3: the console over x16-kit/console (2026-12-29).** X16 Logo's
  console (its text over the bitmap, the layouts, the line editor,
  MORE) became x16-kit/console, with an io layer so its test runs on a
  PC too; Logo builds from it (every test as before, resident RAM 3
  bytes more). Forth's prompt and ACCEPT on it, as above. The line
  editor and layouts are in bank 6 (7,663); resident RAM ends at $4D4B
  (the rest of the console, the history's code). Bank 2 had no room for
  the calls to a C f_putc (the KERNAL's CHROUT keeps its registers, a C
  function doesn't, so each caller saves more), so the kernel words'
  names moved to bank 1 and are read across at start-up. A dummy echo
  file in the test build, as Logo's, took a drive channel files.fs
  needs (-37): the test build prints through CHROUT as before instead.
  23 tests at 2 MB; typed in x16emu (-bas): the 80 x 60 prompt, Up's
  recall, a moving turtle's trail growing while the prompt waits, in
  LORES's strip.
- **Phase 3: the file system's words over x16-kit/dos (2026-12-29).** X16
  Logo's DOS helpers (the status, commands, the listing and its CD
  around a folder) became x16-kit/dos, with a PC stand-in that answers
  as CMDR-DOS does (its codes, and its patterns: a * ends one, as the
  emulator showed); Logo builds from it (every test as before; its own
  status copy for bank 15 renamed drive.h). Forth's words above, in a
  new bank 17 (13 was 1.7 KB short): the kernel moved to 18, data to
  26, headers 27-28, EDIT 29-35, the history 36, DIR's names 37
  (FORTH.BNK holds 1-18; the banks are all named in forth.h now).
  `forth/tests/dos.fs`: a folder made, three files and a folder in it,
  DIR FILES DIRS, a pattern, a path and pattern, DIR" in a word, a bad
  command, a missing folder, the clean-up; it leaves the card as it
  found it, run after run. 24 tests at 2 MB and 512 KB; the 2012 suite:
  no errors.
- **Phase 3: Forth's memory (2026-12-29; Tim: an allocator behind the
  scenes, 24 KB of data space, an 8 KB fast area, far memory, "The
  names sound good").** In five steps:
  1. The bank allocator (fbank.c): EDIT's text, the parked sprite
     images, the history and DIR's names ask for banks instead of
     owning numbers.
  2. 24 KB of data space by a page table (banks 26-28; headers to
     29-30). The first try made whileloop 37% slower (5.42 s -> 7.40
     s); page 0's own path and the page chosen when compiling brought it
     back (5.40 s). arrayloop (bench/arrayloop.fs, data across the
     pages) stays about 3% slower (1.61-1.63 s -> 1.68-1.69 s).
  3. FAST and BANKED, with MARKER (forth/tests/fast.fs).
  4. The far words (forth/tests/far.fs: across bank ends, both ways of
     an overlapping FAR-MOVE, to and from data space, MARKER, -8 when
     full). In C the bytes cost 1 KB resident and ran 3-4 times slower
     (4.10 s for bench/farloop's F@ F! loop, 4.44 s for its FMOVEs: the names then):
     in assembly 500 bytes, 1.27 s and 1.14 s.
  5. DIR's names packed in banks, heapsorted: 4,096 names, not 200
     (forth/tests/dirmany.fs: 300 files).
  29 tests at 2 MB and 512 KB, the 2012 suite: no errors; deeprec, fib,
  forloop and whileloop as before. dirmany.fs once printed a few
  garbage names in place of five real ones and then passed 14 times
  running; not explained.
  The audit after it (2026-12-29): far addresses are now checked (-9:
  past bank_top, a high cell past 31, an ordinary run past $FFFF;
  far.fs); EDIT's parked sprite images can't leak their 2 banks. Checked
  and left: a cell at $FFFF (past PAD) takes its high byte from $0000,
  harmless; DIR's garbage looked like the directory stream losing its
  place (names ending in /), not the sort.
- **Bank 8's room (2026-12-29; Tim: a new system bank).** Bank 8 was
  full to the byte (the sound words and EDIT's). EDIT's words (1.7 KB)
  fit no other bank in both builds: the ordinary build keeps
  x16-kit/console's line editor (2.2 KB) in bank 6, which the test
  build leaves out (it reads TEST.IN), so bank 6 looked roomy only
  there. They moved to a new bank 18 (edit18.c), and the rest moved up
  one: the kernel 19, code banks 19-26, data space 27-29, headers 30-31,
  far memory from 32 (8 KB less of it). Bank 8: 6,619 bytes in the test
  build, 6,407 in the ordinary one (1.6-1.8 KB free); bank 18 1,690.
  Resident RAM 6 bytes more (a stub). Lesson: check bank room in both
  builds (`forth/build.sh OUT` without -DFORTH_TEST_FILE too). 29
  tests at 2 MB and 512 KB, the 2012 suite: no errors; whileloop, fib,
  arrayloop as before.
- **Phase 4, step 1: the headers out of resident RAM (2026-12-29; Tim:
  option A, shrink Forth's resident part so it fits inside Logo).**
  Measured first: Forth's core inside Logo would need about 6 KB
  resident (main.c 2.9, resident.s 2.2, the system banks' variables
  1.0) where Logo has about 3 KB, and 82 bytes of zero page where Logo
  has 58 ($46-$7F; a 20-cell data stack with 4 spare bytes each end
  fits). find's scan is now resident.s's r_find (assembly); find and
  add_header keep small resident fronts that copy the name; hdr_get,
  hdr_flags, hdr_name and add_header's writing are hdr18.c's (bank 18,
  through cb_peek/cb_poke). Resident RAM 734 bytes less ($73A7 ->
  $70C9, test build). Compiling got faster, not slower: a lookup takes
  12 ms, not 23 (bench/compile.fs, 150 definitions: 33.6 s -> 19.6 s);
  it was still a scan of the whole dictionary, newest first.
  **The names' hash (Tim: "make the hash table"):** 256 buckets in a
  new bank 32 (heads, and each word's next, newest first); resident.s's
  r_hash (from the length, each character from the last: rotate left,
  xor it in lower case) serves both r_find and hdr18.c's add_header_b,
  so the two can't disagree. MARKER and a definition taken back call
  hash_trim, which moves each head past the forgotten words before
  their places are used again. 70 resident bytes; far memory from bank
  33. compile.fs 19.6 s -> 2.01 s (it was 33.6 before step 1); 750
  failed lookups (numbers) 9.0 s -> 0.82 s, 1,500 found 10.1 s -> 0.90
  s. forth/tests/hash.fs: any case, the newest first, MARKER with the
  places used again by other names, a definition taken back. 30 tests
  at 2 MB and 512 KB, the 2012 suite: no errors. songs.fs checked a voice 60 ms after
  PLAYSONG plus the line's interpreting, and failed once that got
  faster: the check is in a word now, at 200 ms. 29 tests at 2 MB and
  512 KB, the 2012 suite: no errors; whileloop 5.28 s, fib 2.14 s.
  Found: 300 such definitions fill code space ("Code space full").
- **Phase 4, step 2: the system banks' resident variables (2026-12-29).**
  Into their own banks' data (only their file uses them): the control
  structures' stack (bank 1), the voices' settings (8), the file tables
  (5). Into data space, above PAD (Forth is given their addresses):
  S"'s two buffers, the pictured number, DOS-MESSAGE's text; ALLOT
  never reaches them, so data space is 248 bytes smaller and PAD is
  still HERE + UNUSED (coreext2.fs); data24.fs's PAD and highest HERE
  moved down by those 248 bytes. The label texts are C locals. Kept:
  the songs' pattern names (bank 10 reads them), CURRENTPATTERN's text.
  Resident RAM 690 bytes less ($710F -> $6E5D, test build). Inside
  Logo Forth's core would still need about 4.0 KB resident against
  Logo's 3.0. 30 tests at 2 MB and 512 KB, the 2012 suite: no errors.
- **Phase 4, step 3a and 3b: Forth's core apart from FORTH.PRG
  (2026-12-29).** 3a: the core's sources name their own sections
  (.fsys1-5, .fhdr, .ffar, .fkernel; forth.ld puts them in banks 1-5,
  18, 17, 19) and its bank numbers come from forth.h and forth.inc, or
  from logo_forth_banks.h/.inc in a build with FORTH_IN_LOGO: FORTH.PRG
  and FORTH.BNK came out byte for byte the same. 3b: main.c split into
  fcore.c (the core's resident part: tib, the bank helpers, the
  headers' fronts, the stubs into the core's banks, push and pop,
  data_take, REFILL) and fmain.c (FORTH.PRG's program: the prompt's
  loop, reading lines, the fast area, the stubs into the X16 words'
  banks and engines); f_x16 moved from resident.s to fx16.s; the X16
  words' table (sys6.c), its count and EDIT's prelude are the
  program's, read by the core as data (fsys.h "the program's part");
  far memory's (FAR-ALLOT) and FAR-UNUSED became core words (bank 5's
  numbers, far17.c in FAR_BANK). The core linked alone with a
  stand-in main needs only f_putc, forth_read_line, fast_mem, f_x16,
  forth_x16_word, the X16 table, forth_preludes, the trails hook and
  x16-kit/console's con_readline. Resident RAM 16 bytes more (two
  stubs). 30 tests at 2 MB and 512 KB, the 2012 suite: no errors.
- **Fast PIXEL and SETPIXEL (2026-12-29, Tim: the pixel speed-up
  first).** demos/sand's all-Forth version was only 10x Logo's: each
  PIXEL or SETPIXEL went from compiled code through f_x16 and the C
  (about 110 us). fx16.s's f_x16 now takes them first: in the 320x240
  mode, SETXOR off and (SETPIXEL) a colour below 256, the pixel's VRAM
  byte is y * 320 + x, set or read through VERA's port 0, off-screen
  pixels left alone (PIXEL 0 there); anything else goes the usual way,
  which also reports the errors. About 20 us a call; 140 resident
  bytes; every other X16 word two compares more. The interpreter's
  calls stay the C's, so forth/tests/fastpixel.fs checks each against
  the other (x 0, 255, 256, 319; rows 0-3 and 237-239; off the screen;
  a bad colour; SETXOR). First try: the two LSRs making the address's
  middle byte lost the low byte's carry (PIXEL found grains at x
  256-319). sand3.fs, 10 grains: 1.69 s -> 1.12 s (0.95 s with its
  variables FAST), against Logo's 16.8 s. 31 tests at 2 MB and 512
  KB, the 2012 suite: no errors.
- **Phase 4, step 3c: Forth's core runs inside Logo (2026-12-30).**
  `make build/x16forth/LOGO.PRG LOGO_FORTH=1 X16_DIR=build/x16forth`
  links it, and FORTH "text / FORTH [list] interprets Forth (Forth's
  output on Logo's console; the core starts at the first call). What it
  took:
  - **The data stack out of zero page (Tim: option 2).** Reserving
    zero page for Forth shrinks the compiler's room for locals: up to 30
    bytes cost Logo nothing, 36 and more made its banks overflow. With
    FORTH_DS_ABS (set by FORTH_IN_LOGO) the stack is f_stack in ordinary
    RAM, reached absolute,X: every access is written DS+n,x (forth.inc;
    DS 0 gives FORTH.PRG the very same zero page instructions),
    sty_s/sty_a/lda_ind/sta_ind/fetch_cell/store_cell for the forms the
    65C02 has no absolute,X for, and the compiler's c_zx (sys.c) writes
    either form (the comparisons' inner branch is measured, not fixed).
    FORTH.PRG can be built that way too, and passes all 31 tests at 2 MB
    and 512 KB and the 2012 suite. Its cost, FORTH.PRG absolute against
    zero page: sand 0%, whileloop +1%, forloop +5%, fib +6%, arrayloop
    +7%. (The snowfall showed +22%, but only because its words fell
    across two code banks: far calls, not the stack.) Inside Logo Forth
    needs 12 bytes of zero page.
  - **Logo's zero page pinned** (all 32 bytes named: hal.h ZEROPAGE,
    the kits' GFX_ZP and CON_ZP), so nothing of Logo's moves out.
  - **Resident RAM:** no FAST inside Logo for now; no far memory there
    (the far words give -9, their assembly left out; no allocator,
    lforth.c gives its variables); Forth's input line, ACCEPT's line and
    its name buffers in Logo's REPL line (idle while FORTH runs: the
    linker's --defsym); the FORTH primitive's body, data_take, refill
    and d_peek16 in banks; the C wrappers as stubs; the kernel copied
    to the code banks a byte at a time. x16-kit/console's test-file
    reader went into the line editor's bank, for every test build.
  - The banks: Forth's code 26-32 in LOGO.BNK (Logo's CODE_BANKS 32),
    its code banks 33-35, data space 36-38, headers 39-41, then Logo's
    evaluator stack (42-49) and heap (from 50: 14 banks on 512 KB).
  Logo's C stack room with Forth: 1,388 bytes (release), 1,090 (test),
  against Logo's own peak of 535. Logo's emulator suite on that build:
  93 at 2 MB and 512 KB, the other two only listing the new FORTH
  primitive. Plain Logo byte for byte as before; Forth 31 tests in both
  stack forms; kit-test all.
- **Phase 4, step 4: FORTHDEFINE, FORTHCALL, FORTHLOAD (2026-12-30).**
  Logo's ways into Forth beside FORTH (src/forth/lforth31.c, in Forth's
  bank 31, which has room; the table's entries are lforth.c's stubs, as
  its 4-bit bank field can't name 31):
  - **FORTHDEFINE "name n** makes a Logo procedure of n inputs (up to
    16) running the Forth word of that name: `to name :a :b` /
    `(forthcall "name :a :b)`, made PF_RUN so the body's value is its
    output (as a template's), and buried like a primitive (SAVE leaves
    it out: a new session runs FORTHLOAD and FORTHDEFINE again). Inputs
    go onto Forth's stack as cells (whole numbers -32768 to 65535, else
    "Forth: sq doesn't like 70000 as input"); what the word leaves is
    the output: nothing, a number (signed), or for two or more cells a
    list, the deepest first. A word that takes more than it was given
    is an error.
  - **Fast calls.** A Logo procedure call costs about 1 ms on top of a
    primitive's (measured: 0.2 ms against 1.2 ms), more than a Forth
    word's whole work in the snowfall (0.3-0.4 ms), so calls of a
    FORTHDEFINE procedure written in a procedure or a line are parsed
    straight to the hidden primitive "{forth with the word's xt as a
    first input (parse.c, under LOGO_FORTH: a PF_RUN procedure, which
    only templates are otherwise, and they have no names; lf_fast checks
    the body). An xt fits a fixnum inside Logo (NDICT 4 code banks:
    15 bits). Measured: 0.74 ms a call of `dup *`, against ABS's 0.39;
    the rest is Logo's evaluator, which every primitive call pays.
    APPLY and the rest run the body, FORTHCALL finding the word by name
    (1.0 ms).
  - **Parsed trees hold xts**, so whenever Forth's dictionary changes
    (nwords or cp after any Forth ran: a definition, MARKER) defgen goes
    up and procedures are parsed again, finding the xts afresh: a word
    redefined in Forth is what Logo's calls reach.
  - **FORTHCALL "name inputs...** (with parentheses for other than one
    input) runs a word by name without defining anything.
  - **FORTHLOAD "file** reads Forth's source a line at a time through
    Logo's file HAL, as if typed; REFILL reads on in the file
    (forth_read_line). An error closes the file and says where:
    "Forth: nosuchword isn't defined, line 3 of fl2.fs".
  - **Errors are Logo's:** Forth's message (on_error, which also puts
    STATE and the stacks back) goes into Logo's error message instead of
    the screen (f_putc's lf_to_err): "Forth: Division by zero", caught
    by CATCH "ERROR. FORTH's text errors likewise.
  - FORTH's text past 160 characters, and a FORTHLOAD line past 159,
    are errors, not cut (as Logo's LOAD).
  - **SETPIXEL and PIXEL inside Logo** (the X16 table's first words,
    FORTH.PRG's numbers). The fast path is in the kernel (kernel.s
    lk_setpixel, lk_pixel, under FORTH_IN_LOGO), which every code bank
    holds, so compiled code reaches it from f_x16 (lforth.s, resident,
    about 30 bytes) with no resident copy: in 320x240, not text-only
    (x16-kit/console's con_mode, now exported: Logo's SETPIXEL shows a
    text screen's drawing) and a colour below 256. Otherwise, and from
    the interpreter, lf_x16_b in bank 31 does what Logo's SETPIXEL does
    (gfx_line; PENREVERSE is the turtle's, so not XOR'd) and PIXEL
    (0 off the screen, as FORTH.PRG's).
  - **demos/sand version 2** (Logo decides, Forth does the work), all
    timed as the difference between two runs, so start-up and loading
    don't count: sand2 (`fall x colour` in Forth, which grains and where
    in Logo) 0.75 s for 10 grains, against sand1 (Logo) 16.1 s and
    sand3 (FORTH.PRG) 0.66 s; snowfall2 (Logo calls `frame` once a
    frame, restarting the settled flakes itself) 0.49 ms a flake a
    frame, against 11.5 ms and 0.41 ms. demos/sand/README.md has the
    tables.
  - **Room:** about 75 resident bytes in all; bank 31 3.5 KB. x16-kit/
    console's cell() (a 32-bit multiply) had been copied by LTO into
    every caller: out of line except for put_at (each character), and
    scroll steps a row's address instead of multiplying: plain Logo
    gains 94 resident bytes (release; test build 111) and prints 14%
    faster (300 lines scrolled: 9.03 s -> 7.77 s). Logo's C stack room
    with Forth now 1,342 (release) / about 1,100 (test).
  - Open then (done the same day, below): no STOP key in a running
    Forth word.
  - Tests: tests/logoforth/ (forthdefine.lg, forthload.lg,
    forthpixel.lg), run by `make emu-logoforth-test` on the LOGO_FORTH=1
    test build, at 2 MB and 512 KB. Logo's own suite there: all but the
    two that list every primitive.
- **How Forth inside Logo differs from FORTH.PRG (2026-12-30, Tim:
  "make sure all of the differences ... are documented").** Found by
  comparing WORDS in the two builds (285 words inside Logo, 507 in
  FORTH.PRG; none only inside Logo) and probing the words both have.
  For readers: docs/reference/16-forth.md, "How it differs from X16
  Forth" (the full list), notes in the Forth reference's entries
  (FAST, FAR-BUFFER:, FAR-UNUSED, REFILL, ABORT, QUIT, BYE, INCLUDE,
  INCLUDED, OPEN-FILE), FORTHHELP's line after a word that isn't there
  (it tries `' name`), and the Forth guide's chapter 18 (now 19).
  - Not there: the X16 words but SETPIXEL and PIXEL (lforth.c's table);
    the preludes' words (EDIT and its words, HELP, DIR", DOS", CD) and
    the rest of FORTH.PRG's program words (MORE, DIR, FILES, DIRS, DOS,
    DOS-STATUS, DOS-MESSAGE, the checksums).
  - Memory: FAST_SIZE 2 (FAST then "Data space full" until BANKED); no
    far memory (FAR-BUFFER: "Data space full", FAR-UNUSED 0); NDICT 4
    code banks against 8; data space 24 KB in both; HERE lower (no
    preludes).
  - Running: no prompt; FORTH one line (160), FORTHLOAD a file; the
    stack, BASE, STATE and words kept between calls; REFILL false at
    the end of FORTH's line; errors are Logo's ("Forth: ...", CATCH
    "ERROR), QUIT and ABORT too; BYE ends the FORTH call (bye_flag),
    words kept; Ctrl+C not caught by CATCH "ERROR; Logo's WHEN waits
    for the word; output on Logo's console (Logo's MORE pages it).
  - Files: Forth's file words open with the KERNAL directly, so they
    ignored Logo's SETPREFIX (FORTHLOAD goes through Logo's file HAL and
    follows it); fixed with the long names below. The two kept separate tables over the same logical
    file numbers 4-9, so a file open in one made opening in the other
    fail. Fixed the same day (Tim: "fix the file clash"): each side's
    search skips the numbers the other has open (Forth's open_file
    with fsys.h LFN_TAKEN_ELSEWHERE reading Logo's in_use; Logo's
    fopen_b reading Forth's f_open; both resident, and lforth.c checks
    the tables are one size), so six files in all, in either language.
    The tables stay two, each closing its own (CLOSEALL only Logo's).
    tests/logoforth/forthfiles.lg. Plain Logo and FORTH.PRG unchanged
    (the macros are 0 there).
  - Fixed on the way: REFILL with no line to read (inside Logo at the
    end of FORTH's text; FORTH.PRG's test build at the end of TEST.IN)
    set >IN to 0, so the line ran again from its start (a loop that
    ended "Stack full"); now >IN stays and the line goes on (hdr18.c
    refill_b).
- **Long file names, and SETPREFIX for Forth inside Logo (2026-12-31,
  Tim: "Can the limit be raised to 255 to match the host system?
  Otherwise users could be locked out of their own files").** Measured
  on the ROM's own DOS (R49, x16emu -sdcard, not -fsroot's stand-in):
  the KERNAL passes at most 255 characters (SETNAM's length is a byte),
  and the DOS takes them all: a 251-character name with ",S,W" and a
  251-character path wrote and read back; FAT names go to 255. Paths
  work as "dir/name" (what Logo's SETPREFIX makes) and CMD's
  "//dir/:name", in OPEN, "S:" and "R:", but "R:" wants both names in
  full ("R//SUB/:NEW=OLD" looks for OLD in the current folder), and "@:"
  with the "//dir/:" form is a syntax error. So names are now up to 248
  characters with the folder (255 less "@:" and ",S,W"), in Logo
  (hal.h HAL_NAME_MAX, 40 before) and Forth (fsys.h FNAME_MAX, 40).
  - Where the long names live, as banks 10-12, 15 and 20 are full and
    Logo with Forth has no resident RAM or C stack to spare (its bank
    check wants 1 KB of C stack): DOS strings are built in the top half
    of Logo's 512-byte REPL line (repl.c repl_line, idle while a program
    runs; hal/x16/file.h DOS_NAME), not on the C stack; inside Logo
    Forth's file words build there too (past tib and ACCEPT's line,
    which aren't in use while a file word runs). Not pbuf: writing to a
    file read to its end reopens it in the middle of printing a word
    from pbuf (tests/filepos.lg caught it). Not a resident buffer: that
    left 959 bytes of C stack. x16-kit/dos takes DOS_CMD_BUF for its
    listing's command. FORTH.PRG builds in its own resident f_namebuf
    (it has 10 KB of C stack). Inside Logo the three name hooks share
    one stub (fsys.h lf_names), for resident RAM.
  - Names kept for reopening: Logo's streams keep their path as a heap
    string (streams.c stream_path; filepos.c asks through hal.h
    file_path, so it keeps no table); SETPREFIX's folder (prefix.c
    prefix_word) and EDITFILE's file (repl.c ed_fname) are heap words
    too; SAVE keeps its name as one while it prints. core/fname.c
    (bank 24) has the helpers, as banks 10 and 12 had no room. Forth's
    paths are the program's (fsys.h fname_keep/fname_get): FORTH.PRG a
    resident table, inside Logo strings in Logo's heap (lforth31.c
    forth_fname, GC roots).
  - SETPREFIX inside Logo: sys5.c take_name puts fsys.h fname_prefix's
    folder (Logo's, lforth31.c) before every name that doesn't start
    with /: OPEN-FILE, CREATE-FILE, INCLUDE, DELETE-FILE, RENAME-FILE
    (both names), FILE-STATUS. FORTH.PRG's has none (its CD moves the
    DOS's folder).
  - RESIZE-FILE shorter now copies FORTH.TMP back over the file instead
    of renaming it (a rename across folders, and two long paths in one
    255-character command, would fail). Forth's DIR lists names up to
    254 characters (was 40), EDIT edits names up to 248.
  - x16emu's -fsroot card (its stand-in for the DOS, reading a folder
    of the host) takes only 79 characters in all: a 73-character name
    with "@:" and ",S,W" writes, 74 doesn't. So the long names are
    tested on the ROM's own DOS: `make emu-sdcard-test` runs
    tests/sdcard, forth/tests/sdcard and tests/logoforth/sdcard on a
    fresh copy of x16emu's sdcard.img.zip for each test, the card's
    files copied onto it (x16-kit/emutest's new EMU_SDCARD: mtools, or
    macOS's hdiutil and mount; Logo's from a card of LOGO.BNK and
    LOGOLIB only, as its build folder won't fit the 100 MB image). The
    host suite runs tests/sdcard too. tests/logoforth/forthprefix.lg
    (routine, -fsroot) uses names that fit the emulator's card.
  - Costs: plain Logo's C stack 4,510 -> 4,450 bytes; Logo with Forth's
    1,345 -> 1,227 (its test build 1,146 -> 1,036, over the bank
    check's 1,024); FORTH.PRG's 12,104 -> 9,991 (its tables); bank 24
    +~100 bytes.
  - Limits left: REQUIRE remembers names as typed, so after SETPREFIX
    to another folder it takes a same-named file there as included;
    Logo's (FILES) with no input still lists the current folder, not
    SETPREFIX's (as before). A Logo heap string is made when Forth
    opens a file inside Logo: with the heap full, that is Logo's out of
    room error in the middle of a Forth word (as any Logo error there).
- **The STOP key (2026-12-30), FORTH.PRG and inside Logo.** Ctrl+C or
  Pause/Break stops a running word: "Stopped" and back to the prompt in
  FORTH.PRG (CATCH sees -28, user interrupt), Logo's own "Stopping..."
  inside Logo (not caught by CATCH "ERROR, as for Logo's instructions).
  How the X16 does it (x16-rom R49, tmp/x16-rom): the KERNAL sets a
  private byte (kernal/kbdbuf.s stkey) when Ctrl+C goes into the
  keyboard queue; STOP ($FFE1) reads it, and on a press also closes the
  channels and empties the queue, so it can only be asked between
  instructions (BASIC and Logo poll it). The plain read isn't in the
  jump table. The public way to see a key from the interrupt is the
  custom key handler at $032E (the Reference's Editor chapter, R43 on):
  the keyboard driver calls it for each key going down or up, before it
  becomes a character, with the key's number, and takes it back.
  - resident.s r_keyhdl, on that vector, sees C down with Ctrl
    (kbdbuf_get_modifiers, $FEC0, only reads a byte) or Pause/Break and
    sets f_lim, a new zero page byte, to $FF; it hands the key on, so
    the KERNAL queues the Ctrl+C as ever.
  - The stack check at each loop's back edge compared X with #DS_LOW;
    it now compares with f_lim (cpx zp: the same 11 bytes, a cycle
    more), normally DS_LOW, so with $FF the next pass of any loop fails
    it and r_ds_err stops the word (f_lim back first, so a CATCH can go
    on). MS and KEY test it too. Endless recursion already ends in
    "Return stack full". Measured: forloop 1.75 -> 1.76 s, whileloop,
    fib, arrayloop within noise.
  - A word ending in RECURSE has no back edge either: `;` makes its last
    call a jump, so it is a loop that never fills the return stack (the
    Forth guide found `: forever recurse ;` running for ever). sys.c
    c_tail, making that jump, turns the `jsr r_rs_chk` before it into
    `jsr r_stop_chk` (the STOP key's test alone; no stack grows): fib
    1.98 -> 1.95 s, deeprec the same, as other recursion is untouched.
  - A press before a line (or a call from Logo) is forgotten as it
    starts (forth_stop_clear). Putting the handler in and out is banked
    (.fhdr, fcore.c's stubs); FORTH.PRG takes it out at its end, X16
    Logo in hal_shutdown, after the 60 Hz dispatcher.
  - Testing: x16emu's typed keys (-bas) go straight into the keyboard
    queue, past the driver, so no test can press a key the handler
    sees. The test builds (FORTH_TEST_STOP) also hook the interrupt
    vector: n $4FF C! has the key handler see Pause/Break n interrupts
    later, as the driver would call it. forth/tests/stop.fs (loops,
    a counted loop, MS, KEY, CATCH) and tests/logoforth/forthstop.lg.
    A real Ctrl+C in the emulator's window goes through the driver
    (x16emu's keyboard.c), for a hand test.
  - Room: about 65 resident bytes (release; 88 in the test build, with
    the test hook), and one more byte of zero page (FORTH.PRG 83, inside
    Logo 13). Found to pay for it: x16-kit/console's MORE question ("--
    more --", once a screenful) had been inlined into con_putc, the
    printing of every character; with CON_MORE_BANK (Logo: bank 21) it
    is banked behind a stub: plain Logo +77 resident bytes (release),
    +129 (test build), printing as fast. Logo's C stack room with Forth
    now 1,354 (release) / 1,146 (test).
- **Phase 2, FORTH.PRG on its own:**
    `POSTPONE`, `[IF]`, and the rest.
  - The Double, String and File Access word sets.
- **Phase 3:** graphics, turtle, sound and sprite words over the
  existing C services, the new hardware (MIDI), and the editor (done). Order
  (Tim, 2026-12-28): graphics (done), sound and songs (done), the
  mouse and joysticks (done), the turtle (done, with PENREVERSE and
  FILL as FLOOD), then sprites (done); the editor (done, 2026-12-29).
- **Phase 4:** Forth inside Logo (`FORTH`, `FORTHLOAD`,
  `FORTHDEFINE`). Banks (Tim, 2026-12-29: option 3; "There is only so
  many features that fit into 512kb and a 1MB recommendation isn't an
  undue burden"): Forth's core (about 10 banks: the interpreter and
  compiler, the kernel, a code bank, data space, the headers) is a Logo
  module, reserved at start-up unless LOGO.CFG says `leave forth` (then
  its banks go to the heap, as the other modules' do); on 512 KB it
  comes out of the heap (about 30 banks to 20), on 2 MB from above it.
  What grows (more code banks, data pages, far memory, EDIT's and DIR's
  scratch) comes from one allocator, fbank.c's moved into x16-kit/banks,
  over the banks Logo's heap doesn't take (66 and up on 2 MB; what
  left-out modules free on 512 KB). 1 MB or more is the recommended
  machine for Logo with Forth; 512 KB works, with little room for Forth
  to grow. The engines (survey, 2026-12-29): Forth's words use Logo's
  (one screen, sound chip, sprite table, mouse, 60 Hz hook): free where
  Logo's entry is resident (graphics, the console, sprites' VERA side,
  most of sound), one more far call (about 13 µs) where it is banked
  (turtles about +3% a word, input, songs, sprite motion); Forth's File
  Access words share Logo's table of open files (both use 4-9). EDIT:
  Logo's, its F-keys running Logo's EDIT.Fn procedures (Tim: "Use
  Logo's for now"); FORTHLOAD the file after. FAST inside Logo: a 1 KB
  fast area to start, from Logo's spare C stack, more if Logo's rarely
  used resident code moves to a new bank (Tim, 2026-12-29). The aim:
  "the focus should be on 1mb+ machines, with 512KB able to run at
  least one language or the other" (on 512 KB, Logo with `leave forth`,
  or FORTH.PRG alone).
- **Phase 5:** the docs, and a guide section on moving a slow Logo
  procedure into Forth.

## Later: floating point, only if users ask (Tim, 2026-12-31)

Decision: X16 Forth ships with whole numbers and fixed point only. The
Forth guide's chapter 18 teaches fixed point (scales, `*/` and
rounding, 4.12 with `FX*` from `M*` and shifts, a sine table, a 3D cube,
a fractal fern with zooming, the Mandelbrot set as an exercise), and
Logo with Forth's library has `FX` and `UNFX` (lib/FORTHLIB) to carry
Logo's decimals across. If users ask for real floats after the
release, revisit this; until then nothing below is planned.

What adding them would mean, worked out 2026-12-31:

- **The standard:** Forth 2012's optional Floating-Point word set, as
  Gforth, SwiftForth and VFX have it: a separate float stack (the
  standard allows floats on the data stack; nearly every system keeps
  them apart, and portable programs assume it), at least 6 deep;
  `F+ F- F* F/ FNEGATE FABS FMIN FMAX`, `FDUP FDROP FSWAP FOVER FROT`,
  `F@ F! FVARIABLE FCONSTANT FLITERAL`, `S>F F>S D>F F>D`, `F< F0< F0=`
  (flags on the data stack), `F. FE. FS. REPRESENT >FLOAT`, `FLOATS
  FLOAT+ FALIGN`, and the extension's `FSQRT FSIN FCOS FATAN2 FEXP FLN
  F**`. Literals need an exponent (`1.5e0`, `1e`): `1.5` stays a
  double integer's form, which X16 Forth doesn't read today either.
- **The name clash, settled (Tim, 2026-12-31):** far memory's words
  were `F@ F! FC@ FC! FMOVE FFILL`, and standard floats need `F@` and
  `F!`. Renamed before the release to `FAR@ FAR! FAR-C@ FAR-C!
  FAR-MOVE FAR-FILL`, one family with `FAR-BUFFER:` and `FAR-UNUSED`
  (`L@` and `W@` avoided: a Forth 200x proposal's, for fixed-size
  memory access; `X...` is the extended characters'). No old names
  kept: nothing had been released with them.
- **The arithmetic, two ways:**
  1. llvm-mos's soft-float, 32-bit IEEE `float`: the same format and
     the same results as Logo's decimals (src/core/number.h), so
     FORTHDEFINE could pass a Logo decimal straight onto the float
     stack, and inside Logo the code is already there. FORTH.PRG would
     carry its own copy: about 7 KB in x16-kit/float's size test (its
     smaller helpers included), in banks, behind far calls.
  2. The ROM's 5-byte BASIC floats through the X16's math jump table:
     almost no code, but slower, a different format from Logo's, and
     bound to the ROM's zero page use.
  Option 1 is the likely one: one format for both languages.
- **The parser:** when a word is neither a defined word nor a whole
  number, the interpreter would try `>FLOAT` on it (only if it has an
  E), inside Logo too.
- **Costs to check:** the float stack's RAM (6+ entries of 4 bytes,
  resident or in a bank), the banks for the words and the arithmetic,
  the C stack inside Logo (no room to spare: Logo with Forth's test
  build has 1,036 bytes, the minimum is 1,024), and HELP and the
  reference.
- **Speed:** a soft-float multiply is hundreds of 6502 instructions;
  `FX*` is one `M*` and two shifts. Games and drawings would still use
  fixed point; floats would be for convenience (science, money with
  large ranges, ports of programs from other Forths).

## Proposal: arrays, words and lists from Logo to Forth (2026-12-31)

Tim: arrays by reference, words (strings) by value, arrays of 2 or 3
dimensions, and lists, even if only through LISTTOARRAY; for the snow
in the Forth guide's chapter 19, Forth looping over an array of flakes
should beat Logo's loop. Not built: for Tim's answers (end).

**What there is to work with.** A Logo array is not one block of
memory: it is a tree of 8-byte heap nodes (obj.h: a T_ARRAY root,
T_AVEC nodes of 3 members each, height about log3 of the length), in
Logo's heap banks. Each member is a 16-bit handle: a whole number from
-16384 to 16383 held in the handle itself, or a node (a bigger whole
number, a float, a word, a list, another array: MDARRAY's arrays are
arrays of arrays). Inside Logo, Forth has its 24 KB of data space and
no far memory. Today only numbers cross, as copies (FORTHDEFINE's
inputs on the stack; what is left, the output).

**Saying what each input is.** FORTHDEFINE's number of inputs stays
(all numbers, as now); a list says each input's kind:
`forthdefine "name [array number]`, with `number`, `word`, `array`
and `list`. FORTHCALL goes by what it is given: an array is an array,
a list a list, a word that is a number a number, any other word a word.

### A. Arrays, by reference

**A1, Forth reaches into Logo's own array (proposed first).** The
Forth word gets one cell, the array's handle, and Forth inside Logo
gets words that read and write the array where it is, through C in a
Logo bank:

- `ITEM@ ( arr i -- x )`, `ITEM! ( x arr i -- )`, `ITEMS ( arr -- n )`:
  Logo's ITEM and SETITEM with Forth's @ and !; i counts as Logo's
  ITEM does, from the array's origin (1 unless made otherwise).
- `2ITEM@ ( arr i j -- x )`, `2ITEM! ( x arr i j -- )`, `3ITEM@`,
  `3ITEM!`: MDITEM and MDSETITEM for 2 and 3 dimensions, in one call.
  A member that is an array comes back as its handle, so `ITEM@`
  chains for any depth.
- A member must be a whole number from -32768 to 32767 (or an array);
  a float, word or list is a Forth error naming it. `ITEM!` stores a
  small number in the handle, a bigger one in a new node.
- It is by reference: Logo sees every change at once, and every name
  sharing the array does too. Works with every array there is, made
  by ARRAY, MDARRAY or LISTTOARRAY, nothing to convert.
- Safety: the arrays given to the word are protected from the
  collector while it runs (Forth's stack isn't a GC root). A handle
  kept in a Forth variable for a later call may be stale by then: the
  words check that it is still an array (an error, not a crash), and
  the guide would say not to keep them.
- Cost, to measure: each access is a far call and a walk down the
  tree (5 levels for 100 to 243 members), perhaps 50 to 100 µs. For
  100 flakes, 4 accesses each, 20 to 40 ms a frame besides the
  drawing; Logo running the same loop takes over a second a frame
  (about 700 simple statements a second). Code: a few hundred bytes in
  a Logo bank and seven headers; nothing resident.

**A2, arrays kept in Forth's memory (only if A1 is too slow).**
`FORTHARRAY [100 2]` in Logo would make an array whose members are
cells side by side in Forth's data space, row after row; Logo's ITEM,
SETITEM, MDITEM, MDSETITEM and SHOW work on it (a T_ARRAY flag),
members whole numbers from -32768 to 32767 only. Forth gets its
address and uses `@ ! MOVE FILL` at full speed (an access a few µs).
Costs: room in the 24 KB, shared with Forth's own data (far memory
later, once Logo with Forth has a bank allocator); a small allocator
there, freed when the collector drops the array; every array
primitive taught the new kind. Much more work than A1, so only if the
snow measured with A1 says so (the perf gate).

### B. Words, by value

A `word` input is copied into a scratch area in data space, and the
Forth word gets ( addr len ). Each word input has its own copy, and
the area is given back when the word returns (HERE as it was).
Whatever Forth does to the copy stays in the copy: by value, as Logo
expects of a word that can't change. Up to 255 characters (Logo's
longest word); a number given for a word input goes as its printed
text. Later, if wanted: a `word` output, Forth leaving ( addr len )
for Logo to make a new word from (`forthdefine "name [word] [word]`).

### C. Lists

1. LISTTOARRAY, then an `array` input (A1): works as soon as A1
   does. LISTTOARRAY copies, so it acts as by value, which is all a
   list can be anyway.
2. A `list` input: a list of numbers copied into the scratch area as
   cells, the word getting ( addr n ), to read with `@` at full speed
   and no array made in Logo's heap. A list of equal-length lists of
   numbers gives ( addr rows cols ), one level more ( addr d1 d2 d3 ),
   row after row. Not rectangular, or something not a whole number, is
   an error naming it.
3. Lists of words (packed as counted strings, ( addr n )): only if
   asked for.
4. Out: several numbers already come back as a list; a large answer
   would go into an array passed in (A1).

### The snow with A1 (a sketch, not run)

Logo makes the flakes, Forth moves them all one pixel each step:

```logo
to snowfall :n :steps
localmake "flakes (mdarray (list :n 2) 0)
for [i 0 :n - 1] [
  mdsetitem (list :i 0) :flakes random 320
  mdsetitem (list :i 1) :flakes random 240
]
forthload "SNOW.FS
forthdefine "flakes.step [array]
repeat :steps [flakes.step :flakes]
end
```

```forth
\ SNOW.FS: every flake down a pixel; at the bottom, back to the top
: flake ( arr i -- )
  2dup 0 2item@ >r  2dup 1 2item@     ( arr i y )  ( R: x )
  r@ over 0 setpixel                 \ rub out
  1+ dup 239 > if drop 0 then
  r> over 1 setpixel                 \ draw lower down
  rot rot 1 2item! ;
: flakes.step ( arr -- )  dup items 0 do dup i flake loop drop ;
```

Status (2027-01-01): A1, A3, A2 and FORTHFREE below were tried on
branch try-forth-arrays, merged into main as they are, and documented
in both guides and the reference (Tim). B and C are not built.

### Trial of A1 (2026-12-31, branch try-forth-arrays)

Tim's answers: A1 first, on a branch; indexes from 0; the kinds'
names as proposed; floats by an explicit conversion. Built: ITEM@
ITEM! ITEMS 2ITEM@ 2ITEM! 3ITEM@ 3ITEM! (lforth31.c, bank 31: 7,561
of 8,188 bytes), arrays passed by FORTHCALL as their handles, and
FORTHDEFINE's kinds list (`number` and `array` for now). Two errors of
Logo with Forth's own: "Not a Logo array", "No such item, or not a
whole number". tests/logoforth/forthitems.lg. Cost: 2 resident bytes
(the error codes' table): the test build's C stack 1,034 (minimum
1,024), the ordinary one 1,242, FORTH.PRG 9,989.

Found on the way: a table in lforth31.c equal to array.c's pow3 was
merged with it by the link-time optimiser, into bank 31, and Logo's
own arrays (bank 6) read garbage; and a switch's jump table, or tests
the compiler turns into a lookup table, go into resident .rodata
whatever the bank (the new errors are said in sys2.c's logo_error,
before on_error's switch, and the words are told apart by arithmetic).

Measured (x16emu, TIMER, 100 flakes in an MDARRAY, one pixel each a
step, as the sketch above):

| | a step | per flake |
|---|---|---|
| Logo's loop (MDITEM, MDSETITEM, SETPIXEL) | 0.86 s | 8.6 ms |
| Forth's loop with 2ITEM@ and 2ITEM! | 0.21 s | 2.1 ms |
| Forth's loop over its own table (baseline) | 0.025 s | 0.25 ms |

One access: ITEMS 0.12 ms (the far call into bank 31 and back),
ITEM@ 0.28 ms on a 3-member array and 0.42 ms on 100, 2ITEM@ 0.67 ms,
2ITEM! 0.68 ms; SETPIXEL 0.03-0.05 ms. So A1 is 4 times Logo's speed,
and the cost is the fixed part of each access, not the tree walk (a
largest-first table in place of the powers worked out: 4%, reverted).
Faster needs fewer calls: copying a whole array into a Forth table and
back in one call each (A3 below), or A2.

**A3, proposed after the trial: copy in, work, copy back.**
`ITEMS>CELLS ( arr addr -- )` copies an array's members (all of them,
row after row for an array of arrays) into cells at addr, and
`CELLS>ITEMS ( addr arr -- )` copies them back. One call each, walking
the tree once in order (a leaf's three members together), perhaps
0.03-0.05 ms a member, then the work at full speed: for the snow
about 10 ms of copying and 25 ms of work a step, 20 or more times
Logo's speed. This is also where Tim's explicit conversion of floats
fits: `FX-ITEMS>CELLS` and `CELLS>FX-ITEMS`, the same with each member
times 4096 on the way in and divided on the way out (Logo's FX and
UNFX), or a Logo library FXARRAY that makes a converted copy first.

### Trial of A3 (2026-12-31, the same branch)

Built: `ITEMS>CELLS ( arr addr -- )` and `CELLS>ITEMS ( addr arr -- )`,
every member in order, an array of arrays row after row (MDARRAY's),
members made where there were none on the way in. Bank 31 had no room
for any of it: the words are in src/forth/lforth28.c (bank 28: ITEM@
and the rest) and lforth30.c (bank 30: the two copies), with the
helpers both use in lforth_items.h (each bank its own copy). Bank 28
is reached through one resident stub (6 bytes), bank 30 from bank 28
through a stub kept in bank 28 itself: far_tramp reads a stub's bytes
before it maps the other bank, so a call between banks this way costs
no resident RAM (x16-kit's check_banks.py now allows and checks such
stubs; its README says so). Resident cost of the whole trial: 8 bytes;
the test build's C stack 1,028 (minimum 1,024).

Room was the hard part. llvm-mos's code for this is large: about 2 KB
for the two files' 400 lines, more than any one free bank had. What
made it fit: no switch (its jump table is resident), no table equal to
array.c's, number.c's conversions not used (2 KB when brought in), the
helpers out of line, and 2ITEM@ and the rest as ITEM@ applied level by
level (0.80 ms, against 0.67 ms done in one pass, which didn't fit).

Measured (x16emu, TIMER, the same 100 flakes):

| | a step | against Logo |
|---|---|---|
| Logo's loop | 0.86 s | 1 |
| Forth, 2ITEM@ and 2ITEM! per flake (A1) | 0.25 s | 3.5 times |
| Forth, CELLS out, a Forth table, CELLS back (A3) | 0.106 s | 8 times |
| Forth's own table only (no copying) | 0.025 s | 34 times |

The copies: an MDARRAY [100 2] 37 ms out and 44 ms in; the same 200
numbers as one flat array 25 and 32 ms (0.13 to 0.16 ms a member). A
first version that found each member from the top took 0.42 ms a
member; walking the tree once in order halved it. What is left is the
heap's node functions and data space's d_poke, each a resident call
that maps a bank and back, several a member: a copy in assembly with
the banks mapped once per leaf might be several times faster, but
needs resident RAM there isn't. A2 (arrays in Forth's own memory)
stays the only way to the 34 times.

### Trial of A2 (2026-12-31, the same branch)

Tim: keep A3 (and A1) as the fallback, for arrays a program already
has; try A2; keep the in-bank stub whatever happens.

Built: `FORTHARRAY n`, `FORTHARRAY [r c]`, `FORTHARRAY [d1 d2 d3]` and
`(FORTHARRAY dims origin)`: the members are cells side by side in
Forth's data space, row after row, taken as ALLOT takes them (HERE
moved by lforth31.c lf_allot itself, with ALLOT's test for room), all
0 to start. The array is an ordinary T_ARRAY with AF_CELLS in its
extra and, in c, 0x8000 | the cells' offset from $A000, which the
collector takes for a small number and doesn't trace: no change to
the collector or anything else resident. For more dimensions the rows
are such arrays, held in an ordinary array. prims/array.c's
array_item_impl and array_set read and write the cells (bank 6: 392
bytes, 55 left), so ITEM, SETITEM, MDITEM, MDSETITEM, SHOW, COUNT,
ARRAYTOLIST and the rest work unchanged; a member can only be a whole
number from -32768 to 32767 ("setitem doesn't like 2.5 as input").
Given to a Forth word (lf_run), a FORTHARRAY, or an array whose first
member is one (FORTHARRAY [r c]'s), is the cells' address, for @ and
!; ITEM@ and the copies say "Not a Logo array" to one.
tests/logoforth/fortharray.lg. FORTHARRAY's table entry is in bank 7,
reaching bank 31 through a stub in bank 7 itself (no resident cost);
the entry in prims.def costs 4 resident bytes: the test build's C stack
is now exactly 1,024, the minimum (ordinary build 1,232).

Measured, the same snow: **0.026 s a step, 34 times Logo's loop**, the
same as Forth's own table; Logo sees each step's result at once
(MDITEM).

Limits, as built: the room is Forth's data space (24 KB less Forth's
own data; "Forth: Data space full"), never given back but by a MARKER
made before the array, after which the array must not be used (it
would read whatever took the room). A collector hook to give room
back when Logo drops the array needs resident code (none to spare),
or a small allocator in data space that FORTHARRAY itself reuses.

### FORTHFREE (2026-12-31, the same branch)

Tim: a way to give a FORTHARRAY's room back by hand, as C's free(),
since the collector can't (above); the bytes for it found first.

`FORTHFREE array` gives the room back and makes the array, and every
array inside it, empty: `{}`, an ordinary array of length 0, in every
name that holds it, since they all hold the one header. So Logo can't
reach freed room, and freeing it again is an error ("forthfree doesn't
like {} as input"), as are anything but a FORTHARRAY or arrays of
them, three levels at most (checked before anything is freed). A row
of a 2-D or 3-D one can be freed alone. A Forth word that kept the
cells' address can still use it: Forth's to get right, as after FREE.

The room goes into a table of up to 16 free ranges in bank 31's own
data (lforth31.c lf_give, lf_take, lf_trim), joined when they touch;
FORTHARRAY takes the first big enough before taking more at HERE. 50
FORTHARRAYs of 2,000 cells made and freed in turn, 200 KB in all, fit
in the 24 KB. HERE never comes down to meet a freed range: a MARKER
made after an array would put HERE back up inside room given out
again since. A MARKER that takes HERE below freed ranges is met
instead: ranges at or above HERE are forgotten before each use. If the
table is ever full a freed range that touches none is lost, never
misused.

The bytes: FORTHFREE's table entry is 4 resident bytes; the `la_word`
stub (6) went, as lf_x16_b moved to bank 28 beside the ITEM words it
calls, and Forth's file names (lf_names_b) to bank 30, to make room
in bank 31 (now 8,176 of 8,188 bytes: the test build). The test
build's C stack is 1,026 (was 1,024), the ordinary build's 1,234.
Taking room at HERE no longer runs `here n allot` through Forth's
interpreter, which saved bank 31 about 360 bytes.

### Questions for Tim

1. A1 first, measured on the snow, and A2 only if needed?
2. Indexes from the array's origin, as Logo's ITEM, or always from 0,
   as Forth's tables?
3. The kinds as a list in FORTHDEFINE (`[array number]`), with those
   four names?
4. Floats in an array: an error, as above, or turned into fixed point
   (FX) on the way, for a kind `fxarray`?
