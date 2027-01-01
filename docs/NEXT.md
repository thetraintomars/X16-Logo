# Next steps

Working log of what to do next; the roadmap and history are in
[PLAN.md](PLAN.md) §8, Forth's in [FORTH.md](FORTH.md). Updated
2026-12-29: Logo's Steps 1-8 complete; Step 9 (games) has its demo
games and its audit; next for games, 9g (PLAN.md): the games again in
both languages, and new ones (the city builder dropped, 2026-12-31). X16
Forth (forth/): phases 1-3 done (Forth 2012 word sets; graphics,
sound, songs, input, turtles, sprites, EDIT, the console, the file
system, the memory system); next an audit of the memory work, then
phase 4, Forth inside Logo. All tests pass on host and x16emu 2 MB /
512 KB.

## Resume here

**2027-01-01: Logo's arrays in Forth, merged into main and in the
guides** (Tim). Branch try-forth-arrays merged (fast-forward) and
deleted: ITEM@ ITEM! ITEMS 2ITEM@ 2ITEM! 3ITEM@ 3ITEM! for any Logo
array; ITEMS>CELLS, CELLS>ITEMS to copy one whole; FORTHARRAY (members
in Forth's data space, for @ and !) and FORTHFREE (its room back, to a
table of free ranges in bank 31). FORTH.md, the trials and FORTHFREE
sections, has the design and measurements. Documented: Logo guide
chapter 55, "Arrays: many numbers at once" (the snow: Logo 8.65 s for
10 steps of 100 flakes, Forth on a FORTHARRAY 0.14 s; SNOW.FS);
reference 16-forth, "Arrays and Forth" (an entry for each, so HELP
has them, and FORTHDEFINE's kinds list); Forth guide chapter 19,
"Arrays from Logo" (its Logo examples run by hand: no checker runs
that chapter's Logo). FORTHHELP falls back to Logo's HELP files for
Forth's words only Logo has (ITEMS ...). Room: the test build's C
stack 1,026 (the minimum 1,024), bank 31 12 bytes free. Open: words
(B) and lists (C) from the proposal; FX for arrays.

**2026-12-31: mutability in both guides; a proposal for arrays, words
and lists into Forth** (Tim). Logo guide chapter 36: "A word is never
changed either" and a table of what can change; Forth guide chapter 8:
"What can change" (a compiled S" can be written over, the prompt's S"
buffers used in turn), chapter 19 a short note. The proposal, with
questions for Tim: FORTH.md, "Proposal: arrays, words and lists from
Logo to Forth". Not built.

**2026-12-31: fixed point in the Forth guide; FX and UNFX; floats
later; the games plan** (Tim).
- *Forth guide chapter 18, "Fractions with whole numbers"* (new; Forth
  and Logo is now chapter 19): scales, `*/` and rounding, typing
  fractions in (`FIX`), choosing a scale (overflow: `+` wraps, `*/`
  gives -1), 4.12 with `FX*` (`M*` and shifts: 1000 multiplications
  0.16 s, against 0.23 with `4096 */`), a thrown ball in 64ths of a
  pixel, a sine table and points round a clock, a 3D cube spun in XOR
  (72 pictures in 10.8 s, measured; most of it LINE), a fractal fern
  (Barnsley's rules, half size to fit 4.12; 20,000 points in 40 s) and
  zooming in on a leaf (60,000 points, 117 s), the Mandelbrot set as
  its last exercise. All checked in x16emu (check_forth_guide.py);
  timings with emubench.sh.
- *FX and UNFX* (lib/FORTHLIB, Logo with Forth only): a Logo decimal to
  4096ths (or another scale) and back; FX checks the range, since
  FORTHDEFINE takes up to 65535 and Forth reads 32768 and up as
  negative. tests/logoforth/fx.lg. In the Logo reference (16-forth),
  the Logo guide's chapter 55 ("Decimals", linking to the Forth guide's
  chapter 18; its exercise 4 points there) and the Forth guide's
  chapter 19. A Forth word for Logo can't have `*` in its name (Logo
  reads `fx*` as FX and a multiplication): the guides use FXMUL.
- *Fixed by the way:* check_forth_guide.py's example files left out
  the data lines under a CREATE (the sine table here; the second half
  of chapter 16's `widths`, so examples/forth-guide/16-sprites.fs drew
  its ball from garbage). check_guide.py's Forth card now has all of
  lib/FORTHLIB. make_guide_page.py links to another guide's chapter.
  Screenshots there get 900 s (EMU_TIMEOUT).
- *Floats:* not for the release; FORTH.md, "Later: floating point",
  has how, if users ask. Far memory's words renamed the same day to
  leave the standard float names free (Tim): `F@ F! FC@ FC! FMOVE
  FFILL` are now `FAR@ FAR! FAR-C@ FAR-C! FAR-MOVE FAR-FILL`, with
  `FAR-BUFFER:` and `FAR-UNUSED`; no old names kept. Changed: sys2.c's
  table, comments, the reference (06), the guide's chapter 11,
  forth/tests/far.fs, bench/farloop.fs, FHELP.
- *Games:* PLAN.md 9g. The city builder dropped (Tim still planning
  it). Next: revisit the games we have one at a time (noughts and
  crosses, worm, duel, orbits, duel 2), each in Logo, in Forth, and in
  Logo with Forth; then new games, arcade-style ones in Forth among
  them. Which first: to agree with Tim.

**2026-12-31: long file names, SETPREFIX for Forth** (Tim). Names up
to 248 characters with the folder, in Logo and Forth (the DOS's 255,
measured on the ROM's DOS); Forth inside Logo follows SETPREFIX.
FORTH.md, "Long file names". Open: Tim's read of the references.

**2026-12-30: Forth inside Logo's differences documented** (Tim).
docs/reference/16-forth.md's last section lists them all; Forth
reference entries and FORTHHELP note them (FORTH.md, "How Forth inside
Logo differs"). REFILL with no next line fixed (hdr18.c). Then the file clash fixed:
Logo's and Forth's open files share 4-9, each skipping the other's
(tests/logoforth/forthfiles.lg). Open: Forth's file words ignore
SETPREFIX (documented).

**2026-12-30: FORTHHELP in Logo with Forth** (Tim). Logo's library
reads FORTH.PRG's help files: FORTHHELP "dup, and F1 in EDITFILE on a
.FS file (FORTH.md, HELP). check_guide.py takes refNN (ref16).

**2026-12-30: MORE, F1 in EDIT, HELP's files** (Tim: "We should have
a more, not a special case"). FORTH.md, HELP: MORE is the console's
pager (forth/tests/more.fs); F1 in EDIT gives HELP on the word at the
cursor (EDIT-WORD; forth/tests/edit.fs, and by hand in x16emu); HELP
closes its file on any error or stop; THROW -2 keeps ABORT"'s message.
The Forth reference is on the Pages site. Open: HELP inside Logo with
Forth, Tim's read.

**2026-12-30: the Forth word reference and HELP** (Tim).
docs/forth-reference/: 16 groups, every word FORTH.PRG has for users
(not the (edit-...) internals or the test checksums), each with its
stack picture and an example checked in x16emu by
tools/check_forth_guide.py (`ref`, `ref03`: each file a session, the
stack emptied before each block, the help files on the card). HELP in
FORTH.PRG (FORTH.md, HELP): FHELP.TXT/FHELP.IDX from
`tools/make_help.py --forth` (make rebuilds and checks them). The Forth
guide's chapter 1 mentions HELP, its README links the reference;
chapter 7's printed address moved (A04C). Open: MORE for long entries,
F1 in EDIT, HELP inside Logo with Forth, the reference on the Pages
site, Tim's read.

**2026-12-30: the phase 5 chapter, first draft** (Tim: chapter 55, its
own part 7 "Faster with Forth"; the planned games part is now part 8).
docs/guide/55-forth.md, checked in x16emu on the LOGO_FORTH=1 test
build: just enough Forth, FORTH / FORTHDEFINE / FORTHLOAD / FORTHCALL,
chapter 42's chaos game moved into Forth (CHAOS.FS: 25x, 10.07 s
against 0.4 s for 1,000 dots, emulated clock), Logo placing the corners
with the turtle, errors and CATCH. check_guide.py takes chapter
numbers (55), and its Forth-build pictures end in FULLSCREEN (no test
markers in them). README: how to build Logo with Forth. Open: a
reader-facing way to get Logo with Forth (a release download, not
make); the reference has no entries for FORTH and friends yet; Tim's
read.

**2026-12-30: both guides on GitHub Pages** (Tim). https://thetraintomars.github.io/X16-Logo/: a
front page, logo/ and forth/, each guide one page as before.
tools/make_guide_page.py builds build/site (both guides; titles, banner
text and pictures per guide in its GUIDES table, the parts listed from
each README's "## Part" headings; the Forth chapters numbered from their
file names). .github/workflows/pages.yml builds and deploys it on each
push to main that changes a guide or the script (Pages source: GitHub
Actions). The old claude.ai artifact of the Logo guide is no longer
updated.

**2026-12-30: Tim's first read of the Forth guide.** Chapter 10: IF
(why it is immediate, step by step, and the error at the prompt) and
the tick (a variable, EACH-NUMBER, ['], a menu table) given examples.
Chapter 11: far memory for other data (a 256 x 160 tile map, names as
32-byte records). Chapter 16: how the ball's image is laid out (a
text picture, BALL-ROW's stack step by step), a strawberry in many
colours drawn as rows of hex digits, and images made from numbers,
grabbed from the screen with PIXEL, and saved and read with
WRITE-FILE / READ-FILE. Its picture has a colour key of FILLRECT
swatches: x16emu's GIF merges colours with few pixels, so without them
the sprite's reds came out nearly black. check_forth_guide.py takes
chapter numbers (10 16). A release version without the working notes:
Backlog.

**2026-12-30: the Forth guide started** (docs/forth-guide/; Tim: a
guide to Forth itself first, standalone, teaching FORTH.PRG, its own
folder). PLAN.md has the outline as Tim changed it (part 1 plain
Forth, memory, text, debugging, how Forth works and speed included;
part 2 the X16's pictures, turtle, sound ...); all 18 chapters written
(first draft) and checked; chapter 18's Logo examples by hand in Logo
with Forth. Writing it found that a word ending in RECURSE
(a jump: a loop) couldn't be stopped with Ctrl+C: fixed at no cost. tools/check_forth_guide.py runs each
chapter's ```forth blocks in FORTH.PRG in x16emu (make test runs it):
the test build marks errors (@@error@@) and, given "\ @@lines" first,
ends each line's output as the prompt does (and in picture sessions
takes the frame before the test markers, the text cleared). Next: Tim's
read of the Forth guide; a web copy (make_guide_page.py); the Logo
guide's chapter on moving slow Logo into Forth.

**2026-12-30: the guide can check Forth chapters** (docs/guide/PLAN.md,
Tim: a separate build with both): `<!-- build: forth -->` runs a
chapter's examples in x16emu on Logo with Forth inside; ```forth
file=NAME blocks become its FORTHLOAD files. Forth stays out of the
standard build (it would cost every Logo 3 KB of resident RAM). Next:
the phase 5 chapter, moving a slow Logo procedure into Forth.

**2026-12-30: the STOP key in Forth** (FORTH.md): Ctrl+C or Pause/Break
stops a running Forth word, in FORTH.PRG ("Stopped") and inside Logo
(Logo's "Stopping..."), through the KERNAL's custom key handler ($032E)
and the loops' existing stack check (no measurable cost). Tests
simulate the key (x16emu's typed keys bypass the driver); Tim's hand
test with a real Ctrl+C in the emulator's window stopped the word.
Pause/Break is untested by hand (no such key on Tim's keyboard). Also the
console's MORE question banked: plain Logo +77 resident bytes.

**2026-12-30: FORTHDEFINE, FORTHCALL, FORTHLOAD; sand2 and snowfall2**
(FORTH.md, phase 4 step 4). `FORTHDEFINE "fall 2` makes a Logo
procedure running the Forth word FALL; calls are parsed straight to
Forth (0.74 ms a call, a Logo procedure's would add 1 ms); results
come back as numbers or lists; Forth's errors are Logo's ("Forth:
Division by zero", CATCH "ERROR). FORTHLOAD "file reads Forth source.
Forth's SETPIXEL and PIXEL work inside Logo, the fast path in the
kernel (every code bank has it: no resident RAM). demos/sand: sand2
(Logo decides, Forth falls) 0.75 s for 10 grains against 16.1 s (Logo)
and 0.66 s (Forth); snowfall2 0.49 ms a flake a frame against 11.5 and
0.41. `make emu-logoforth-test` runs tests/logoforth/. Also: the
console kit's cell() kept out of line, scroll without a multiply a
row: plain Logo +94 resident bytes, printing 14% faster. Logo's C
stack with Forth: 1,342 (release) / about 1,100 (test). Next: the
phase 5 guide chapter; open: more X16 words inside Logo (LINE, the
turtle ...) as room allows. (The STOP key: done, above.)

**2026-12-30: Forth runs inside Logo** (FORTH.md, phase 4 step 3c):
`make build/x16forth/LOGO.PRG LOGO_FORTH=1 X16_DIR=build/x16forth`;
FORTH "|: sq dup * ; 7 sq .| prints 49. Forth's stack is absolute,X
there (FORTH_DS_ABS; FORTH.PRG can be built so too, all tests pass;
0-7% slower). Logo's C stack room 1,388 (release) / 1,090 (test).
Next: the fast pixel path in Logo's f_x16 (needs room), FORTHLOAD,
FORTHDEFINE, then sand2. Resident RAM is tight: the test build has 66
bytes to spare above Logo's 1 KB C stack minimum.

**2026-12-29: Logo's zero page pinned; Forth's stack inside Logo.**
Every variable Logo keeps in zero page is now named so (hal.h
ZEROPAGE, ZEROPAGE_DATA; the kits' new GFX_ZP, CON_ZP, CON_ZP_DATA):
ordinary Logo byte for byte as before. Found: -mreserve-zp shrinks the
compiler's room for locals; up to 30 bytes costs Logo nothing (+300
bytes of code, fib circles foreach buildlist within 1-2%), 36+ makes
banks 9 and 10 overflow, 58 four banks. So (Tim: option 2) inside Logo
Forth's data stack moves out of zero page (absolute indexed, a page of
ordinary RAM), FORTH.PRG keeping its own; Forth needs about 10 bytes of
zero page there.

**2026-12-29: fast PIXEL and SETPIXEL** (fx16.s; FORTH.md): 110 us ->
20 us a call; sand3.fs 1.69 s -> 1.12 s (0.95 s FAST); Logo 16.8 s.
demos/sand/README.md has the table. Next: phase 4's narrowed scope.

**2026-12-29: phase 4 step 3c started; the sand comparison.** `make x16
LOGO_FORTH=1 X16_DIR=build/x16forth` links Forth's core into Logo
(src/forth/: banks 26-41, Logo's side of the hooks, a first FORTH):
it doesn't fit yet. Resident about 1.4 KB over without FAST, and
-mreserve-zp=58 made the compiler drop Logo's hot zero page variables
(banks 9 and 10 overflow): they must be pinned. Inside Logo Forth's
data stack is 20 cells; Forth's kernel symbols are fk_ (Logo has w_).
Ordinary Logo and FORTH.PRG byte for byte as before. Tim: Forth inside
Logo is Logo's fast-procedure language (no FAST, far memory, EDIT,
file words there for now); option A. demos/sand/: sand1.lg (all Logo)
16.8 s for 10 grains, sand3.fs (all Forth) 1.69 s: only 10x, as each
PIXEL/SETPIXEL costs about 110 us of dispatch. Next (Tim): the pixel
speed-up, then phase 4's narrowed scope, then sand2 (Logo deciding,
Forth working) and the comparison for the guide.

**2026-12-29: phase 4 started (Tim: option A).** Step 1, Forth's
headers out of resident RAM (FORTH.md): r_find in resident.s, the rest
in bank 18 (hdr18.c); 734 bytes less resident, compiling 41% faster.
Then the names' hash (bank 32, far memory from 33): compiling 10x
faster again (compile.fs 33.6 s -> 2.0 s in all); hash.fs.
Next: the system banks' resident variables into their own banks, then
a resident core that Logo can link (no main loop, Logo's console).

**2026-12-29: Logo's low RAM, for Forth inside Logo** (Tim: 1 KB of FAST
to start; rarely used resident parts out, into existing banks).
Logo's C stack peak over its whole x16emu suite: 535 bytes
(tests/cstack.lg), of about 3.2 KB. Moved: error.c's messages built
from values (err_procref, err_no_value ... err_bad_value) to bank 9 as
core/errmsg.c behind far.c stubs (420 bytes); hal_fopen's work into
bank 15 (124); file_name_arg to bank 7 (122); x16-kit/console's
recolor_rows to bank 20 by a new kit setting, CON_RECOLOR_BANK (216).
Resident RAM now ends at $8DEE (was $9160): 882 bytes, C stack room in
the test build 4,072 (was 3,186). Kept resident: err_simple and
err_cant_open (their strings may be in the caller's bank), err_msg,
hal_fputc (console output to a file, from any bank). Banks: 9 has 195
bytes free, 15 222, 7 487, 20 208. Logo host 103, x16emu 95 at 2 MB
and 512 KB; kit-test all; Forth 29. Next: phase 4.

**2026-12-29: phase 4's banks decided** (Tim: option 3, a 1 MB
recommendation is fine): Forth's core a Logo module reserved at
start-up (LOGO.CFG `leave forth`), its growth through one allocator in
x16-kit/banks over the banks Logo's heap doesn't take. FORTH.md Phase
4 has the details. Next: which of Logo's engines Forth's words share.

**2026-12-29: bank 8's room** (Tim: a new system bank). EDIT's words
moved from bank 8 (full) to a new bank 18 (edit18.c); the kernel and
code banks are now 19-26, data space 27-29, headers 30-31, far memory
from 32. Bank 8 has 1.6-1.8 KB free, bank 18 6.5 KB. Check both builds
for room: the ordinary build puts x16-kit/console's line editor in
bank 6 (2.2 KB) and the test build doesn't. Forth 29 tests at 2 MB and
512 KB, 2012 suite no errors. Next: phase 4 (Forth inside Logo),
starting with how its banks come from Logo's.

**2026-12-29: Forth's memory** (Tim: an allocator behind the scenes, 24
KB of data space, an 8 KB fast area, the far words): fbank.c's
allocator (scratch from the top, far memory up from bank 31); data
space 24 KB by a page table (whileloop as before, arrayloop ~3%
slower); FAST and BANKED (whileloop's variables there: 2.23 s against
5.38 s); FAR-BUFFER: F@ F! FC@ FC! FMOVE FFILL FAR-UNUSED (double-cell
far addresses, high cell 0 an ordinary one; the bytes in resident
assembly, ~500 bytes); DIR's names packed and heapsorted, 4,096 not
200. New tests fast.fs, data24.fs, far.fs, dirmany.fs; Forth 29 at 2
MB and 512 KB, 2012 suite no errors. dirmany.fs failed once (garbage
names) and not again in 14 runs: watch it. Next: Tim's (the same
allocator for Logo was discussed, not decided).

**2026-12-29: Forth's fast graphics words** (Tim: x16-kit/gfx's parts
Forth lacked, without slowing anything): SETXOR, FILLRECT (new kit
gfx_rect), LABELAT, FILLPOLY, in bank 13 (gfx13.c; bank 6 was full);
the stored turtles moved to bank 17 as bank 15 had filled to the byte.
x16-kit/gfx's test gained two pictures (rectangles, text, a star; PC
and X16 agree), so gfx_text and gfx_poly are covered there now.
forth/tests/graphics2.fs. Forth 25 tests at 2 MB and 512 KB, 2012
suite no errors; Logo host 103, x16emu 95; kit-test all. Next (Tim):
talk about Forth's memory system (lower-level, more general ways than
DIR's fixed slots).

**2026-12-29: x16-kit/dos; Forth's file words.** Logo's DOS helpers
(status, commands, the listing with its CD into a folder) are
x16-kit/dos, with a PC stand-in matched to what CMDR-DOS answered in
x16emu (a bad command 30; * ends a pattern). Logo builds from it (host
103, x16emu 95, the self-test). Forth: DIR FILES DIRS (sorted, folders
first), DIR" pattern", CD name, DOS" command", DOS-STATUS, DOS-MESSAGE
in a new bank 17 (kernel 18, data 26 ...); MD and RD by DOS" (and the
other commands), documented in FORTH.md and the kit's README.
forth/tests/dos.fs. Forth 24 tests at 2 MB and 512 KB, 2012 suite no
errors; kit-test all (14). Found: x16emu's PC folder erases only the
first match of S:pattern. Next: Tim's.

**2026-12-29: x16-kit/console; Forth's prompt on it** (Tim: Logo's
modern line editor, not the screen editor; 80 columns). Logo's console
(x16/console.c's drawing, layouts, line editor; con.c's MORE, recall,
puts) is x16-kit/console with an io layer (VERA or a PC's array) and
hooks; Logo builds from it (host 103, x16emu 95, the self-test;
resident 3 bytes more). The kit's test (talk.h: scrolling, the strip,
editing, history, STOP, MORE, 40 columns) agrees on the PC and in
x16emu. Forth: fcon.c (f_putc for all output, the prompt and ACCEPT
on con_readline, a 32-line history in bank 35, trails while waiting),
SPLITSCREEN FULLSCREEN, 80 x 60 text, strips under LORES and HIRES;
its tests' expected output loses the KERNAL colour codes TEXTSCREEN
printed. Forth 23 tests at 2 MB. Next: the file system words (DIR,
FILES, CD, DOS", DOS-STATUS; MD and RD by DOS" for now, documented).

**2026-12-29: SETTRAIL ( n -- ) in Forth** (Tim's form): 0 a line, 1-255
a dot every n frames; the task's hook counts the frames and puts each
dot in a resident ring of 32, drawn with the line trails (tmove.fs).
Forth 23 tests at 2 MB and 512 KB, 2012 suite no errors. EDIT's F1 help
tried by Tim: works. Next (Tim): the text console over the bitmap, then
the small pieces (the file system's first), both to discuss.

**2026-12-29: the turtles and graphics finished (Tim: FILLED ( colour
xt -- ); moving turtles with trails; one edge mode for turtles and
sprites).** x16-kit/gfx gained gfx_text (LABEL, with the font moved
there) and gfx_poly (FILLED's fill); Logo builds from them, its tests
as before (host 103; x16emu 94 and gc.lg, which timed out in a slow
emulator and passed alone in 90 s; the last commit's build was as slow:
alloc.lg 77 s both). Forth: LABEL, FILLED, TELL, WHO, SETSPEED,
SETVELOCITY, SPEED, VELOCITY (docs/FORTH.md); turtle2.fs and tmove.fs,
their pictures and trails with Logo's checksums. Forth's banks moved
again: gfx's fill side 15, the sprites and motion 16, the kernel 17,
data 25, headers 26-27, EDIT 28-34. x16-kit/sprite gained
sprite_motion_notes. Forth: 23 tests at 2 MB and 512 KB, 2012 suite no
errors; kit-test all. Not checked by eye: trails drawn while the
prompt waits for a line (drawn when it comes back, by design), and
dotted trails (Logo's [dots n]: not in Forth).

**2026-12-29: x16-kit/edit and Forth's EDIT.** Logo's full-screen editor
(editor.c, edbuf.c, edscreen.c and the host's screen) is x16-kit/edit,
with hooks for keys, waiting, files, the screen coming up and going,
the key list; Logo builds from it (src/edit_config.h), every test as
before, resident RAM 57 bytes smaller, bank 21 the same. The kit's test
types a script of keys (cut, paste, find, a message, F2, F8) on the PC
and in x16emu, reading the screen back from VERA. Forth (Tim: files,
DEFER function keys, Logo's map with the sprite images parked in banks
31-32): `EDIT name`, EDIT-F1/F7/F8/F9 with first actions (keys, no use,
save and INCLUDE, save as), EDIT-SAVE EDIT-DONE EDIT-FILE EDIT-RENAME
EDIT-MESSAGE EDIT-LINE. Banks: the editor 14, kernel 15, data 23,
headers 24-25, the text 26-30. x16-kit/sprite gained sprite_save_bank.
Forth 21 tests at 2 MB and 512 KB (edit.fs new, from
make_edit_test.py), 2012 suite no errors; Logo host 103, x16emu 95, the
self-test; kit-test all. By hand in x16emu (typed with -bas; F2 is
`\X89`): the real keyboard's EDIT typing and saving a file, and a
sprite's image intact after EDIT and F10 in LORES.
Next (Tim): the turtles and graphics (TELL, moving turtles, FILLED,
LABEL).

**2026-12-29: x16-kit/sprite, step 4: Forth's sprite words.** SPRITE-LOAD
(images from data space into 16 KB of VRAM, $14400-$183FF), SPRITE,
SPRITE-IMAGE -BPP -SIZE -AT -POS -SHOW -HIDE -DEPTH -FLIP -PALETTE -MASK,
SPRITE-HITS (VERA's) and SPRITE-OVERLAP? SPRITE-HIT (boxes),
SPRITE-VELOCITY and -VELOCITY@ (pixels a second, sprites 1-32),
SPRITE-WRAP -WINDOW -FENCE -BOUNCE, -STOPPED? -BOUNCED?, SPRITE-RESET;
and the turtle's SETSHAPE SETSH SHAPE PUTSH GETSH (256 bytes in data
space). Bank 13 (with gfx's 640x480) holds the motion (the kit's C,
table, task) and the words that move sprites; the rest are in bank 9
behind one FAR stub (13 was 2.4 KB over with them all). The kit gained
sized slots (whole sprites at the edges), a table section and code-bank
setting, and SPR_SIGNED (places -64..959: 620 was read as -404 on the
640-wide text screen). A bug found by the sized test in x16emu: the
wrap's right test is unsigned, so a sprite partly off the left wrapped
the wrong way (the PC's C was signed); fixed. Logo unchanged (LOGO.PRG
identical). Forth: 20 tests at 2 MB and 512 KB, sprites.fs new; 2012
suite no errors; Logo host 103, x16emu 95; kit-test all. Resident RAM
ends at $3729 (+700: the kit's resident sprite code, now used). Next:
Tim's (TELL in Forth, FILLED/LABEL to the kit, K-* keys, hardware
tests).

**2026-12-29: x16-kit/sprite, step 3: motion.** Logo's motion task's
moving part is now the kit's sprite_motion.S (sprite_motion_frame):
a velocity per slot (8.16 a frame), the edges (WRAP, LIMIT, STOP, and
new, BOUNCE), the sprite placed; settings for the table's places, y up,
the origin, the sprite's offset, the wrap notes; two assembler hooks
(Logo's: WHEN [touching]'s notes and the trails, src/sprite_config.h).
Logo's motion.s keeps the gate and WHEN's checks; the bytes of the
moving code are the same instructions as before (compared with the old
bank 5), resident RAM the same (C stack 3,402), bank 5 3 bytes more.
sprite_motion.c: the C API (place, velocity, where, flags, screen) and
the PC's task in C, with C hooks; Logo's host motion_tick uses it. The
kit's test (example/move.h) is built twice, the kit's defaults and
Logo's way (y up, centred), and both print the same in screen pixels,
on the PC and in x16emu. Logo: host 103, x16emu 95 (2 skipped); Forth
19; kit-test all. Next: step 4, Forth's sprite words.

**2026-12-29: x16-kit/sprite, step 2: collisions.** VERA's: each frame
it ANDs the collision masks of sprites whose pixels overlap into ISR
bits 7-4 with SPRCOL (set every frame they overlap, the interrupt
enabled or not: probed in x16emu first); sprite_task.S, a 60 Hz task,
ORs them into spr_hits and clears SPRCOL; sprite_hits(take) reads them.
By boxes: sprite_overlap, sprite_hit. The PC works a frame's collisions
out by boxes (sprite_host_frame). The kit's test: overlapping, apart,
masks sharing no bit, a sprite off: the X16 (by pixels, solid images)
and the PC agree. Logo unchanged; Forth 19 tests. Next: step 3, motion.

**2026-12-29: x16-kit/sprite, step 1: the sprite layer.** Tim: a full
sprite module, with motion now (its README has the plan: 1 the layer,
2 collisions, 3 motion, 4 Forth's words). sprite.c: all 128 sprites,
sprite_put (the 8 bytes at once), setters that read back from VERA,
images from RAM or a RAM bank (with an offset), a VRAM allocator; the
same logic on a PC over arrays, so the kit's test compares the
attribute bytes and images with the X16's. x16-kit/turtle's sprites are
built on it. Logo: resident 3 bytes more (sprite_init turns sprites off
with VERA stepping 8 bytes; the first way cost 68), host 103, emulator
95 (2 skipped), circle_st 1.12-1.15 s. Forth: 19 tests. Next: step 2,
collisions.

**2026-12-29: turtle step 4: FILL.** Logo's flood fill (prims/fill.c's
flood, look, fill_at_impl) is x16-kit/gfx's gfx_flood (gfx_flood.c, in
GFX_FILL_BANK), its store hooks: Logo's evaluator stack for the pixels
waiting and fill_runs on the heap for a dithered pen's runs (src/
gfx_config.h), as before; other programs arrays of 256 each. gfx's test
has two flood pictures (a box with a wall, a dithered 640x480 fill),
the same on a PC and in x16emu. Logo: bank 13 7,895 (-99); host 103;
a whole-screen and a star fill 2.03-2.04 s (2.05-2.06 before). Forth:
FLOOD (Logo's FILL: Core's FILL fills memory, and a turtle FILL hid it:
core.fs failed until renamed) and FILLAT ( x y colour ); 640x480 to a
new bank 13 (bank 6 was 2.4 KB over with the fill helpers), the kernel
to 14. turtle.fs's fills have Logo's checksums. Forth: 19 tests, 2012
suite no errors. Next: Tim's (sprites, motion, TELL, or other).

**2026-12-29: x16-kit/turtle, step 3: X16 Forth's turtle words.**
FORWARD FD BACK BK RIGHT RT LEFT LT HOME SETXY SETX SETY SETHEADING
SETH XCOR YCOR POS HEADING PENUP PU PENDOWN PD PENDOWN? SETPENCOLOR
SETPC PENCOLOR PENPAINT PENERASE PENREVERSE SHOWTURTLE ST HIDETURTLE HT
SHOWN? CLEARSCREEN CS WRAP WINDOW FENCE TOWARDS DISTANCE (sys11.c, bank
11 with the engine; its lines in bank 7). Whole numbers on the stack;
TOWARDS by halving on the engine's sines, DISTANCE an integer square
root. The images are bank 12 of FORTH.BNK; the kernel is now 13, data
21, headers 22-23. turtle.fs's seven pictures have X16 Logo's checksums
for the same drawings (turtle.lg); the turtle's sprite seen in x16emu.
Forth: 19 tests at 2 MB and 512 KB, the 2012 suite no errors. Logo
unchanged. Next: step 4, FILL (MODULES item 6).

**2026-12-29: x16-kit/turtle, step 2: sprites and several turtles.**
turtle_sprite.c (from hal/x16/sprite.c: spr_set, spr_move,
spr_load_images, the shapes' rows; resident; SPR_NOTE is Logo's
WHEN [touching] note) with its PC stand-in (turtle_sprite_host.c, which
hal_host.c's screenshots read); turtle_many.c (from turtles.c: the
stored turtles, turtle_num, the swap, turtles_reset, turtles_home_all;
TELL's told list stays Logo's); spr_turtle_image (the image from the
heading and shape, from Logo's place_sprite, in bank 4 with Logo's
udiv32). The images moved to x16-kit/turtle/sprites/ (make_sprites.py
stays in tools/: it draws Logo's emblem). Logo: bank 4 8,087 (+3 over
before the turtle module), bank 14 7,994 (+1); host 103, emulator 95
(2 skipped); squares 1.18 s, circles 1.52, circle_st 1.12-1.15. The
kit's flock test: three turtles' sprites read back from VERA on the
X16 match the stand-in's on a PC. Next: step 3, Forth's words.

**2026-12-28: x16-kit/turtle, step 1: the engine.** Tim's plan (the
turtle README): the engine, then the sprite, then Forth's words (whole
steps and degrees on the stack, one turtle to start), FILL after,
motion later. turtle.c (from services/turtle.c) and turtle_lines.c
(from lines.c: wrapped, clipped, trails) are the kit's; Logo's ties are
hooks in src/turtle_config.h, all macros: motion (motion_pull, push,
note, aim), the sprite (place_sprite, turtle_hide_sprite), FILLED
(poly_note, poly_ox/oy as the wrap offsets), SETSCRUNCH (sc_xy as
TURTLE_XY), graphics shown on the first move, CLEARSCREEN for the
first told turtle, the start-up's sprites and motion table. Logo's
services/turtle.c is now those hooks and turtle_pos_of/where; lines.c
FILLED's outline. Bank 4 8,047 (-37), bank 17 7,775 (-27); host 103,
emulator 95 (2 skipped); squares 1.20-1.21 s, circles 1.50-1.55,
circle_st 1.10-1.14 (before: 1.20-1.21, 1.52-1.53, 1.12-1.13). The
kit's test draws six pictures with the same checksums on a PC and in
x16emu. Next: step 2, the sprite.

**2026-12-28: x16-kit/input; Forth's mouse and joystick words.** Tim:
in the plan after sound, before the turtle (MODULES item 7b, FORTH.md
phase 3's order). The mouse task (input_task.S from mouseirq.s), the C
side (input.c: mouse_on, mouse_off, mouse_read, joy_read, from
x16/input.c and sndbank.c's mouse_start_x16) and a PC stand-in the
program sets (input_host.c; Logo's hal_host.c sets it from LOGO_MOUSE
and LOGO_JOY). Logo keeps mouse_get and joy_get over it, mouse_on in
bank 11 as before (INPUT_ON_BANK) through a FAR stub, the reads in
bank 15: banks 11 +2 bytes, 15 +7; mouseirq.s is gone. Forth: MOUSEPOS
CLICKPOS BUTTON? BUTTON JOYSTICK JOYSTICK? (bank 6), the pointer's
range following the screen mode, hidden at the end; JOY-RIGHT ...
JOY-A, Forth-style constants for the bits (Tim), their names in bank 6
(bank 2 +43 bytes). The kit's test and
input.fs check what x16emu can with nobody at the mouse (the pointer
at the middle, nothing pressed, no joystick); a press is for trying by
hand (make forth-run: click, then BUTTON .). Logo: host 103, emulator
95 (2 skipped); kits' tests pass; Forth 18 tests (2 MB, 512 KB), the
2012 suite no errors.

**2026-12-28: X16 Forth's song words.** Tim chose parsing words in
Logo's notation: PATTERN name / voice TRACK: steps (the rest of the
line) / END-PATTERN, KIT, DRUM name, SETDRUM, PLAYSONG LOOPSONG (names
in a string), STOPSONG SONG? SETTEMPO MUTE UNMUTE NEXTPATTERN
CURRENTPATTERN BEATNUMBER FADE ERASEPATTERN ERASEPATTERNS (sys9.c).
The drum kit has to start notes on both kinds of voice from the
interrupt, so psg's and fm's voices and song's kit share bank 7 with
nothing else; the words reach it, and the player (bank 10, with a 4 KB
store), through FAR stubs. Forth's banks are now 1-11 (kernel 11, data
19, headers 20-21). Logo's drum names moved into the kit (song_drum,
bank 24 for Logo). The bank checker found two more tables LTO had
merged across banks (sys9.c's note and key-code tables with
fm_bgtext.c's): named sections now. Forth: 17 tests at 2 MB and 512 KB;
a tune's notes measured exact in an x16emu WAV; the 2012 suite no
errors. Logo: host 103, emulator 95 (2 skipped); the kits' tests pass.

**2026-12-28: x16-kit/song.** Tim: songs and drums into the kit (games
in Forth want them). The player (song_task.S from songirq.s; song.c
with the store, the table and the play calls, and its host twin), the
drum kit (song_kit.c from x16/voices.c and the PATTERN stub;
song_events.S, the mailbox and ekit/ekrel from voiceirq.s; song_host.c
from hal_host.c). Logo keeps its notation: prims/song.c reads PATTERN's
lists into song_begin/song_voice/song_step/song_end (a write place a
track, not a multiply a step: bank 23 +99 bytes, the store as much
smaller), SETDRUM's names into song_drum_map; FMV_CLAIM is
song_kit_back. songirq.s is gone; voiceirq.s is the voice task's three
calls; the song's test-build gate moved into vs_tasks (resident +10).
Logo: host 103, emulator 95 (2 skipped), banks 22 7,667 (+28) and 23
6,094; the kit's test plays two patterns (PSG and FM notes with
volumes, a drum on a voice and a ROM drum) with the same levels frame
by frame on a PC and in x16emu. Next: Forth's song words (their
notation is Tim's choice).

**2026-12-28: X16 Forth's sound words.** Over x16-kit/psg (bank 7,
sys7.c) and x16-kit/fm (bank 8, sys8.c), Logo's names and voice
numbers with the inputs on the stack; pitches in hertz or by MIDI
(docs/FORTH.md has the list). The X16 words got numbers of their own
(f_x16), their names moved to bank 6, gfx's 640x480 from bank 8 to 7.
BGPLAY's notation reader moved from Logo's prims/sound.c into
x16-kit/fm (fm_bg_text, with a callback when the queue is full; Logo
lends its udiv16 through FM_UDIV16): Logo's bank 11 +43 bytes (7,809).
Forth's sound.fs gives X16 Logo's checksum for the same sounds
(1561005543; its twin forth/tests/sound.lg); heard in an x16emu WAV.
Forth: 16 tests at 2 MB and 512 KB, the 2012 suite no errors. Logo:
host 103, emulator 95 (2 skipped); the kits' tests pass. Next: the turtle (MODULES item 9) for Forth, or songs and
drums in the kit (Tim: to revisit).

**2026-12-28: x16-kit/psg and x16-kit/fm, step 2: the voices.** Both
kinds at once (Tim). psg: psg_voices.c (voice_*, psgv_quiet, psgv_any,
from x16/voices.c), psg_vtask.S (psgv_task: the envelopes, from
voiceirq.s's vloop; psgv_ev_note, psgv_ev_off for a sequencer's task),
the host model in psg_host.c. fm: fmv.c (fmv_*, from voices.c),
fmv_lfo.c (lfo.c), fmv_rom.S (voicefm.s), fmv_task.S (fmv_task: the
timed notes and the fade; fmv_ev_note, fmv_ev_off, fmv_set, fv_put),
the host model in fm_host.c. New settings: PSGV_BANK/FMV_BANK (Logo:
22), PSGV_FADE/FMV_FADE (Logo: sg_fade), PSGV_ON_START/FMV_ON_START
(vs_start), FMV_CLAIM (Logo's logo_kit_back), FM_CHECKSUM. Logo keeps
the song's mailbox and the drum kit (voiceirq.s, x16/voices.c,
hal_host.c), voices_busy, voices_quiet and fmv_levels; voicefm.s and
lfo.c are gone. Logo: host 103, emulator 95 (2 skipped), bank 22 +80
bytes (7,639), every other section the same, C stack room 3,415. The
kits' tests: notes on the voices give the same checksum and the same
levels frame by frame on the PC and in x16emu (psg 98CD2618 / 10E21CBD,
fm B27E075A / 6CCFABAA). Songs and drums: to be revisited (Tim: games
in Forth want them; x16-kit/sound/README.md says what would move).
Next: Forth's sound words.

**2026-12-28: x16-kit/fm, step 1.** Tim: FM's basics now, then both
kinds of voice in one step, then Forth's sound words. fm_rom.S (the ROM
bridge, from fm.s), fm.c (BGPLAY's queue C side and PLAY's buffer; the
queue's data in FM_BANK), fm_task.S (from sndirq.s), fm_host.c; Logo's
src/fm_config.h (bank 11, $0460, $0500, channel 6). fm.s and sndirq.s
are gone; fm_chosen is a golden-RAM macro on the X16. Logo: host 103,
emulator 95, bank 11 +4 bytes (7,766), C stack room 3,415. The kit's
test plays notes through the ROM and watches the queue on the PC and
in x16emu. Next: both voice engines (voices.c, voiceirq.s, voicefm.s,
lfo.c), the song's events staying Logo's.

**2026-12-28: x16-kit/psg, step 1: tones and BGTONE's queue.** psg.c
(bank 11 by src/psg_config.h), psg_res.c (the resident checksum, which
Logo's FM and voices still add to), psg_task.S (from sndirq.s), and
psg_host.c (from hal_host.c: the same checksum and trace). Logo keeps
BGPLAY's queue (sndirq.s fm_task, now with its own fm_task_reset), the
mouse and snd_quiet. Logo: host 103, emulator 95 (sound checksums
included), bank 11 +10 bytes, everything else the same. The kit's test:
tones on every voice give 56821DBC on the PC and the X16, and the queue
plays out by the 60 Hz task. Next: step 2, the 16 voices (voices.c,
voiceirq.s's vloop), splitting them from the FM voices and the song's
events, which stay Logo's.

**2026-12-28: x16-kit/vsync (sound modules, step 1).** Tim's choices:
three folders (vsync, psg, fm), PSG first, songs and drums stay in Logo
(plan: x16-kit/sound/README.md). The dispatcher is now the kit's
vsync.S (vs_irq, vera_save/restore resident; vs_install placed by
src/vsync_config.h in bank 11; its variables at the same golden RAM);
Logo's task list is src/hal/x16/vstasks.s (vs_tasks, vs_tasks_reset).
Logo: emulator 95 passed with the sound checksums, bank 11 +3 bytes, C
stack room 3,415 (-3). The kit's example counts frames against the
KERNAL's clock; make kit-test runs it. Next: x16-kit/psg.

**2026-12-28: Forth's graphics words over x16-kit/gfx.** New sys6.c in
bank 6: LORES HIRES SETRES RES CLEAN SETPIXEL PIXEL LINE SETPALETTE
PALETTE SETHIRESCOLORS SETDITHER TEXTSCREEN SCREEN-CHECKSUM; gfx in
banks 7-8 (forth/src/gfx_config.h); kernel and code banks now 9-16,
data 17, headers 18-19. 640x480 uses KERNAL mode 0 with a transparent
text background (mode $80's 40x30 text covered the bitmap). New
forth/tests/graphics.fs (checksums equal to the kit's on a PC); 15
Forth tests pass at 2 MB and 512 KB. Next: the sound module
(MODULES.md 7), then the turtle (9) with PENREVERSE and FILL.

**2026-12-28: x16-kit/gfx, the first of phase 3's modules (Tim: proper
modules, fill helpers in).** Logo's bitmap graphics moved into
x16-kit/gfx (commit ee60c8f): one implementation for the X16 and the
host, through gfx_io.h's five routines; bank placement from each
program's gfx_config.h (Logo's src/gfx_config.h: banks 15, 20, 13, 25,
as before). Logo: host 103 passed, emulator 95 passed, banks 1-24 the
same size, bank 25 -17 bytes, C stack room 3,418; squares, circles,
circle_st the same speed. Then the kit's own test: example/pictures.h's
four pictures drawn on the PC (test/test_gfx.c, with checks of XOR,
read, scan, clipping) and in x16emu (example/draw.c) give the same
checksums; x16-kit/gfx/test.sh, in `make kit-test`. Next: Forth's
graphics words over the kit (a sixth system bank, or the prelude), then
the sound module (MODULES.md 7), then the turtle (9).

**2026-12-28: Forth, Facility and the cheap Tools words.** A Forth
prelude in bank 2 (compiled at start-up): structures, PAGE EMIT? EKEY
EKEY? EKEY>CHAR, ? DUMP [DEFINED] [UNDEFINED]. AT-XY MS N>R NR>
(kernel), KEY? TIME&DATE (bank 3), AHEAD CS-PICK CS-ROLL (bank 1),
SYNONYM (bank 4). The suite adds facilitytest and toolstest: eight word
sets, all 0 errors. New forth/tests/facility.fs; 14 tests pass at 2 MB
and 512 KB. Not yet: K-* key constants and EKEY>FKEY (check the X16's
key codes, maybe with Tim at the keyboard), SEE, the NAME> words
(Search-Order). Room: bank 1 1.4 KB, 2 0.5, 3 0.8, 4 0.8, 5 0.9.

**2026-12-28: Forth, the File Access word set (fifth bank).** New
sys5.c in bank 5 (Tim's choice); kernel and code banks now 6-13, data
14, headers 15-16; bank 2 has word numbers 32-63 for INCLUDE-FILE
INCLUDED INCLUDE REQUIRED REQUIRE. The suite loads its files with
INCLUDED and runs filetest: all six word sets 0 errors, 6502 stack 187
(limit 200; RS_LOW now $38). New forth/tests/files.fs; all 13 Forth
tests pass at 2 MB and 512 KB. Room: bank 1 1.8 KB, 2 1.1, 3 0.9, 4
0.9, 5 0.8. Next: phase 3 (graphics, turtle, sound words over Logo's C
services), or the optional sets the suite also has (Tools, Search
Order, Facility, Memory, Locals), to choose with Tim.

**2026-12-28: Forth, the String word set.** /STRING (kernel), -TRAILING
BLANK CMOVE CMOVE> COMPARE SEARCH SLITERAL REPLACES SUBSTITUTE UNESCAPE
(bank 4). PAD is now fixed at the top of data space. The suite runs
stringtest too: Core, Core Ext, Double, Exception, String all 0 errors.
Room: bank 1 2.0 KB free, bank 2 1.1, bank 3 1.3, bank 4 0.97, kernel
6.2. Next: File Access (INCLUDED and the file words) needs room: a
fifth system bank (sys5.c, bank 5; the kernel and code banks up one
again) is the likely way, to decide with Tim.

**2026-12-28: Forth, the Double-Number word set.** D+ D- DNEGATE DABS
D2* D2/ D0< D0= D= D< DU< D>S DMAX DMIN 2ROT (kernel), D.R M*/ (bank
3), 2CONSTANT 2VARIABLE 2LITERAL 2VALUE (bank 4). New
forth/tests/double.fs; the suite now runs doubletest and exceptiontest
too: Core, Core Ext, Double, Exception all 0 errors. Banks 2 and 3 have
1.3 KB free each. Next: the String word set, then File Access (with
INCLUDED, so the suite can load its own files).

**2026-12-28: Forth, the Forth 2012 test suite passes.** Tim chose to
download it at test time (licences in docs/THIRD_PARTY.md): `make
forth-suite` (forth/suite.sh, commit 4c87e566, into tmp/). Core 0
errors, Core Ext 0, prelimtest 0 of 57. Fixed: negative ALLOT,
standard WHILE/REPEAT (WHILE under BEGIN), SOURCE/PARSE addresses in
EVALUATE, headers over two banks (14 fields, 15 names: 1,000 words),
the test build's ACCEPT reads the test file. All eleven Forth tests
pass at 2 MB and 512 KB. Next: the Double, String and File word sets
(then the suite's doubletest, stringtest, filetest, exceptiontest).

**2026-12-28: Forth, the rest of Core Ext.** 2>R 2R> 2R@ WITHIN
(kernel), PICK ROLL PAD UNUSED PARSE PARSE-NAME SOURCE-ID REFILL
SAVE-INPUT RESTORE-INPUT and MARKER's run-time (bank 3), S\" BUFFER:
MARKER [COMPILE] (bank 4); REFILL in main.c, SOURCE-ID -1 in EVALUATE.
All of Core and Core Ext are in. Undid memmove (ROLL) and __mulhi3
(bank 2's tables) the compiler had linked. New forth/tests/coreext2.fs;
all eleven pass at 2 MB and 512 KB. Next: the Forth 2012 test suite
(check its licence), then the Double, String and File word sets.

**2026-12-28: Forth, the rest of Core.** Every Forth 2012 Core word is
in: SM/REM FM/MOD M* */ */MOD S>D MAX MIN LSHIFT RSHIFT 2SWAP 2OVER
CELL+ CHAR+ CHARS ALIGN ALIGNED in the kernel (asm, no C 32-bit
division); BL TRUE FALSE STATE >IN as constants (state and tin are
cells now); 2@ 2! FILL ERASE MOVE SOURCE WORD FIND >NUMBER KEY ACCEPT
QUIT ENVIRONMENT? in bank 3. parse_name now consumes the blank after a
name (>IN was one short). KEY/ACCEPT checked by typing into x16emu.
New forth/tests/core.fs; all ten pass at 2 MB and 512 KB. Next: the
rest of Core Ext, then the Forth 2012 test suite (check its licence).

**2026-12-28: Forth, Core Ext words.** CASE OF ENDOF ENDCASE (bank 1),
:NONAME, 0> U> (kernel), VALUE TO, DEFER IS ACTION-OF, C" (bank 4),
DEFER! DEFER@ COUNT (bank 3). VALUE is an inline fused fetch; c_word
now copies inline code from the word's own bank. Also: word names and
messages were resident string literals; now arrays in bank 2's tables
and BSTR, resident -1,136 bytes (ends $1E52). New forth/tests/
coreext.fs; all nine pass at 2 MB and 512 KB. Next: the rest of
Core/Core Ext (2>R, WITHIN, PICK, ROLL, S\", PARSE, >IN, MARKER, ...),
then the Double, String and File word sets.

**2026-12-28: Forth, fourth system bank (Tim: option 1).** New
forth/src/sys4.c in bank 4: CONSTANT VARIABLE CREATE DOES> ' ['] CHAR
[CHAR] ." .( S" ABORT" EVALUATE POSTPONE, using bank 1's helpers
through b1_* FAR stubs (main.c, x16-kit far_tramp). Kernel now bank 5,
code banks 5-12, data 13, headers 14. Bank 1 5,712 (2,476 free), bank 4
1,570, resident ends $2204. Fixed: the keyboard build after
LOAD"FORTH.PRG" saw every line as empty (READST still $40 from LOAD).
All eight tests pass at 2 MB and 512 KB. Next: Core Ext: CASE (bank
1), VALUE/TO, DEFER/IS, :NONAME, 0>, C" (bank 4).

**2026-12-28: Forth, pictured numbers and ABORT".** `<# # #S #> HOLD
HOLDS SIGN .R U.R`; `. U. D. .S` rebuilt on them (sys3.c show), `.S`
prints `<2> 1 2`. Digits by byte-wise short division: 32-bit / and %
had linked 678 resident bytes of library. ABORT" gives -2, or its
message uncaught. New forth/tests/numbers.fs; all eight pass at 2 MB
and 512 KB. Bank 1 7,200, resident ends $2183. Next: the rest of Core
Ext (CASE, VALUE/TO, DEFER/IS, :NONAME, 0>, ...), deciding bank 1's
room first (FORTH.md).

**2026-12-28: Forth, CATCH and THROW.** CATCH is resident (r_catch,
a frame like forth_execute's); errors give Forth 2012's codes
(resident.s err_std), THROW's own number otherwise, -1 THROW is ABORT.
A word that ends with the data stack over/underflowed is caught as -3/-4.
EVALUATE now runs under f_guard, so the calling line is restored before
an error goes on. New forth/tests/catch.fs; all seven pass at 2 MB and
512 KB. Bank 1 7,190. Next: pictured numbers (fixes `.S`), ABORT".

**2026-12-28: Forth, POSTPONE, COMPILE, [IF] [ELSE] [THEN].** POSTPONE
compiles a call (immediate words) or the header index + (postpone),
which compiles the word as the interpreter would. sys_dispatch now
clears the peephole itself (POSTPONE's code reaches THEN through
f_sys); postpone.fs's vv-then test crashes without it. [IF] skipping
is a state in interp_line. Bank 1 7,171 (1,017 free). All six Forth
tests pass at 2 MB and 512 KB. Next: CATCH/THROW, pictured numbers,
then the rest of Core Ext. Bank 1 is filling: the next compiling
words may need a fourth system bank (FORTH.md).

**2026-12-28: Forth, S" and EVALUATE.** S" (compiled: data space; at
the prompt: two 80-byte resident buffers), EVALUATE (copies into tib,
the calling line saved on the C stack, 159 characters at most). Fixed:
." and .( printed the blank after the word. push/pop/data_take kept out
of line: bank 1 6,801 (1,387 free), bank 3 1,458. New
forth/tests/strings.fs; all five pass at 2 MB and 512 KB. Next:
POSTPONE, [IF] [ELSE] [THEN].

**2026-12-28: Forth, DOES> and >BODY.** DOES> compiles `jsr r_does`
(resident.s), which takes the DOES> part's address off the 6502 stack;
sys3.c's do_does patches CREATE's word (FORTH.md). New
forth/tests/does.fs, including the far call between code banks; all
four Forth tests pass at 2 MB and 512 KB. Bank 1 6,850 (1,338 free),
bank 3 2,599. Next: S", EVALUATE, POSTPONE, [IF].

**2026-12-28: Forth, phase 2 step 2 (headers to bank 13).** The word
headers left resident RAM for bank 13 (FORTH.md has the layout):
resident RAM ends at $1DBE (was $3B27), the table holds 512 words, and
names are 31 characters at most ("Name too long" otherwise). New
forth/tests/headers.fs; all three Forth tests pass at 2 MB and 512 KB.
Next: the Forth 2012 Core/Core Ext words (DOES>, S", EVALUATE,
POSTPONE, [IF]), then CATCH/THROW and pictured numbers. Tim replied to
PR #1 and installed the .vsix on this Mac (2026-12-28).

**Shutdown note (2026-12-27, end of session).** Everything is committed
and pushed; only Tim's docs/guide-notes.txt and docs/my-notes.txt are
untracked (never commit them). Where things stand:
- Forth: phase 1 done (prototype + peephole), phase 2 steps 1 (bank
  split) and 2 (headers to bank 13, 2026-12-28) done, and DOES>/>BODY
  S"/EVALUATE, POSTPONE, [IF], CATCH/THROW, pictured numbers, ABORT"
  and a fourth system bank; all of Core and Core Ext, and the Forth
  2012 test suite passes for both, and the Double-Number word set
  the String and File Access word sets, Facility and the cheap Tools
  words (2026-12-28). Next: to choose with Tim (phase 3, Search-Order,
  Locals, ...). New words that
  only use the stacks and memory go in bank 3 (about 2.2 KB free;
  bank 2 has 1.8 KB, bank 4 4.5 KB), compiling
  words in bank 4. Check the
  Forth 2012 test suite's licence before using it.
- Logo: all suites pass; C stack room 3,405; bank 9 has 672 bytes free,
  bank 7 about 200, bank 20 about 940.
- Waiting on Tim: hardware tests before 2027-01-01, guide review about
  2027-01-01..08, cartridge kit D4 after the cartridge is tried on
  hardware, the llvm-mos offer, the three kit repositories. (Done
  2026-12-28: the PR #1 reply, the .vsix installed.)
- Test commands: `make test`, `make kit-test`, `make forth-test`,
  emulator suites one at a time (they share the card folder).

**2026-12-27: Forth, phase 1 (the prototype)**. Tim's decisions: modern
Forth (Forth 2012) with Tali Forth 2 (public domain) as the guide,
16-bit cells, Logo's names for the X16 words where reasonable, start
now, and Forth must reach the new hardware (MIDI) too. The prototype is
in forth/ (build.sh, tests/basic.fs, bench/); the design, the
measurements and the next steps are in [FORTH.md](FORTH.md). It runs in
x16emu: tests/basic.fs passes, and against Logo's benchmarks it is
33-85x faster (fib 65x, forloop 76x, whileloop 33x with data in the
data bank, 43x in ordinary RAM). Recursion stops at 88 deep with a
clear error. To run: `forth/build.sh OUT -DFORTH_TEST_FILE`, copy
FORTH.PRG and FORTH.BNK to a card folder, then x16-kit/emutest's
emutest.sh or emubench.sh. Also changed: x16-kit/banks/check_banks.py
no longer counts an indexed store (`sta $0,x`, zero page at X) as a
write to the bank register; kit-test and Logo's bank checks pass.
Not yet in `make test` or CI.

**2026-12-27: Forth, phase 1 finished.** The peephole in forth/src/sys.c
(literal + `@ ! C@ C! +!` as one access, comparison + `IF WHILE UNTIL`
as one test, a call before `;`/`EXIT` as a jump; resident helpers
r_*_ya for the data bank) and forth/tests/peephole.fs. Measured: fib 51
-> 39 ms (84x Logo), whileloop 66 -> 51 ms (42x), forloop unchanged.
Inside Logo the 6502 stack pointer is $D2 at every primitive (probe in
RANDOM, removed), so Forth there would get about 65-70 calls. `make
forth-test` runs forth/tests/ in the emulator. Bank 1 has 254 bytes
free: phase 2 starts by splitting the C. Details in FORTH.md.

**2026-12-27: Forth, phase 2 step 1 (bank split).** New forth/src/sys3.c
in bank 3 (words numbered from S3_FIRST = 128: output, data space,
BASE, WORDS, DEPTH, ABORT; f_sys picks the bank by the top bit, the
interpreter calls sys3_far). Kernel now bank 4 (DICT0), data bank 12;
push/pop/data_take are resident (main.c). Bank 1: 7,023 bytes.
Known, older: `.S` prints `<2 >` (print_u32 always adds a space); fix
with the pictured-number words.

**2026-12-27: bank room** (Tim: "Examine the banks and propose change
to make more space"). Step 1 done: core/writeerr.c (BANK_WRITEERR) and
prims/redef.c (BANK_REDEF) moved from bank 20 to bank 9: bank 20 has
940 bytes free (was 14), bank 9 has 672. No resident change. Step 4,
the FAR entry points (123 of them, about 3,009 resident bytes, median
22): profiled calls per benchmark at 512 KB: squares 2,465 (gfx_plot),
map 2,081 and mapapply 1,696 (hof, loop_step), whileloop 2,038
(loop_step), circles 771 (angle_big), apply/foreach under 550, fib,
array, listitem, buildlist, applycall under 80 (num_parse). A shared
trampoline at ~60 extra cycles a call would cost at most ~1.5%
(squares). Tim chose the mixed version: the busy six (gfx_plot,
angle_big, hof, loop_step, template_setup, num_parse) stay direct, the
rest go through one shared routine. Built (2026-12-27): x16-kit/banks/
far_tramp.s (44 bytes) and banks.h FAR_STUB/FARV_STUB, 6-byte naked
stubs (jsr far_tramp; .byte bank; .short target-1). The trampoline uses
__rc16-__rc19 (caller-saved, not argument registers: checked on a
compiled probe) and keeps the caller's bank on the hardware stack.
check_banks.py checks each stub's bank and target (TRAMPOLINE setting),
and was shown to catch a wrong bank. 84 stubs (85 in the test build):
C stack room 2,235 -> 3,405 (test build 2,109 -> 3,141). Kept in C: the
busy six; con_readline, hal_freadline, hal_dir_next and turtle_aim,
whose targets grew by 32-161 bytes as stubs (link-time optimisation had
built their constant inputs into the target, which a stub prevents);
and the wrappers with logic (module guards, PROF, several calls).
Moving the stubs also grew bank 7 in the test build past full (it had
10 bytes free), so SETPREFIX/PREFIX moved from core/repl.c to a new
core/prefix.c in bank 20 (BANK_PREFIX), with their table entries in
bank 15 (core/modstub.c, MDL in prims.def) going there through far.c
prefix_op. Lesson: no primitive may sit in bank 1, 5 or 9, which the
table's 4-bit bank field uses to mean banks 17, the motion code and
22 (bank.h); a first try in bank 9 ran the voices' code for PREFIX,
and only the emulator caught it (settings.lg), not the host. Other options, for later: a code
bank 26 when a feature needs it (one heap bank fewer on 512 KB), and
sharing the dos.h helpers copied into 4 banks (87 bytes each).

**2026-12-27: lazy sweeping done** (PLAN.md Step 9b has the numbers):
the allocator's collection only marks, and banks are swept one at a
time as the free list runs low (heap.c node_alloc_low, sweep_next,
finish_sweep). The longest pause with little data kept went from 0.37
to 0.17 s at 512 KB. 149 resident bytes: C stack room 2,287 (test build
2,161). heap_free (NODES, the banner) finishes the sweep, so it maps
heap banks: it must stay resident and never be inlined into banked code
(the bank check caught that once, in the test build). The mark loop
then went from ~107 to ~72 instructions a kept node (PLAN.md): the
longest pause with 15,000 nodes kept is 0.62 s (was 0.95 before both).
C stack room 2,235 (test build 2,109).

**2026-12-26 (roadmap for the next large items, Tim):** three items,
none meant to change the language or the guide much: (1) a code audit
(documentation, structure, readability, stability, space); (2) modules
that can be loaded into banks or left out; (3) parts released as their
own projects (docs/MODULES.md). Order: A. measure (a bank inventory:
bytes per file and feature in each bank, which banks call which; dead
code, module groups, a reply to PR #1); B. audit and regroup one module
at a time (the core audited for speed, not made loadable); C. the
loading mechanism; D. releases. Decisions:
- Modules are for room for new features (code banks 1-24 are all
  full, and each new one takes a heap bank). Machines with less RAM
  are a lower priority. More heap is not a goal: the heap is capped
  at 32 banks by 15-bit handles and already has 31 on a 512 KB X16.
- Modules are chosen at startup, with no cost per call; everything
  loaded is the default. A primitive whose module is not loaded gives
  a clear error. PR #1 (baxtr, demand-paged LRU bank cache, ~60 cycles
  per cross-bank call, 184 commits behind) is not merged as it is; its
  pinned bank for the IRQ tasks and changing data, its read-only code
  banks and its two fixes (DIR's open directory on an error, the
  sound shutdown guard at boot, to check against main) are taken,
  with credit.
- Released parts start in this repo (`x16-kit/`), then each is
  released on its own so a developer can take just the piece they
  need.

**Phase C decisions (2026-12-26, Tim):**
- A module left out gives its RAM banks to the heap. The heap maps a
  handle's bank through a 32-entry table, `heap_banks` (heap.c), so it
  can use any free bank; measured 0-1.4% slower on the 18 benchmarks.
  The cap stays 32 banks, so on 512 KB (30 heap banks since C3) this
  gains at most two heap banks, which leaving out sound alone gives
  (measured: 28,555 -> 30,603 nodes); it pays off as the code banks
  grow.
- Modules are chosen by a LOGO.CFG file beside LOGO.PRG (no file:
  everything), plus commands to unload and load a module while Logo
  runs. LOADMODULE works only if nothing lives in the module's banks
  after a garbage collection (the heap fills them last); otherwise it
  says so and points to LOGO.CFG. Heap data never moves.
- First modules: the sound engine, games (self-moving turtles and
  tiles) and the 640x480 mode. WHEN stays in the core: any
  event-driven program needs it. Line drawing and TOWARDS stay too.
- Steps: C1 the bank table and `heap_add_bank`/`heap_drop_bank`; C2 a
  module registry, LOGO.CFG, and "not loaded" table entries (no cost
  per call) with "loaded?" checks in the core's few calls into a
  module (QUIET, STOP, shutdown, the 60 Hz tasks); C3 regroup the code
  into module banks (CASCADE and angle.c out of bank 24, WHEN and
  TOWARDS out of the games banks, 640x480 out of bank 15); C4 the load
  and unload commands; C5 docs and tests.
- C3's layout (Tim chose A, 2026-12-26; the tight layout without a new
  bank did not fit: bank 23 keeps 2 KB for song patterns, so sound
  needs all of 22-24): a new code bank 25 for the 640x480 module, so
  the minimum RAM is 336 KB and a 512 KB X16 has 30 heap banks with
  every module loaded (31 without 640x480).
  - Core 15: files, input, screen layout, plus CASCADE and the angle
    code (from 24). The lo-res pixel and line stay here (LINE_BANK).
  - Games module 16: self-moving turtles and tiles. The tile
    primitives' table entries are stubs in when.c (bank 17) reaching
    tiles.c through far.c tiles_op: the table's 4 bits can't name
    bank 16 again (5 already means MOT). WHEN [ontile] reads the tile
    copy itself (when.c tile_at), so WHEN works without the module.
  - Core 17: WHEN, TOWARDS and DISTANCE, line drawing (from 16).
  - Sound module 22-24: voices; songs and their pattern store; drums
    (C4 made 24 a core bank for module.c: the module is 22-23).
  - 640x480 module 25: hires.c, screen.c's mode switch, console.c
    con_resize. gfx.c's resident stubs map 25 for 640x480, 15 for
    lo-res; gfx_plot in 640x480 draws a one-pixel hires_line.
  - Resident cost: 49 bytes (C stack room 2,841 -> 2,792): gfx_line's
    choice of bank and tiles_op.
  - For C2: with 640x480 left out, gfx_m stays 0, so gfx.c never maps
    bank 25; HIRES and SETRES 640 need the "not loaded" error, and
    gfx_set_mode (bank 25) must not run (LORES when already lo-res).
- C2 (2026-12-26): core/module.c (bank 15) reads LOGO.CFG
  (`leave sound games hires`, `;` comments; the host reads $LOGO_CFG
  if set) after `@@BEGIN@@`, says what it left out and what it didn't
  understand. Leaving a module out: its table entries (prims[], no
  longer const) are saved (48 at most; 47 today) and pointed at
  p_notloaded, which gives error 13 "<prim> needs the <name> module,
  which isn't loaded"; mod_out ($045B, golden RAM) gets its bit; its
  banks go to heap_add_bank (512 KB: 2 of the 5, then the heap's 32
  are full). Guards on mod_out: the motion and tiles_redraw wrappers
  (far.c), voices_quiet_far and voices_busy_far (sound.c), the 60 Hz
  song and voice tasks (vsync.s), gfx_set_mode (x16/gfx.c and the
  host's). With hires left out, LORES clears the drawing but not the
  text (con_resize is bank 25's). Module membership: VOI entries are
  sound, MOT and the four tile primitives games, HIRES SETHIRESCOLORS
  SETDITHER hires (module.c module_of; a new module primitive must be
  added there if it isn't VOI or MOT). heap_add_bank and
  heap_drop_bank moved to bank 15, their bank-mapping loops resident;
  angle.c to bank 1 to make room. Resident cost 184 bytes (C stack
  room 2,792 -> 2,608). tests/modules.lg runs on the host and the
  emulator (emu_logo_test.sh copies a test's LOGO_CFG fixture onto
  the card as LOGO.CFG).
- C4 (2026-12-26): UNLOADMODULE, LOADMODULE, MODULES. module.c grew
  to about 4 KB, so it moved to bank 24 beside the drum kit's names,
  and bank 24 became a core bank: the sound module is banks 22-23
  (leaving it out frees 2 banks, not 3; the drums' code stays, only
  called from 22-23). The table can't name bank 24, so the module
  primitives' entries, and p_notloaded, are stubs in bank 15
  (core/modstub.c) through far.c module_op; heap_add_bank and
  heap_drop_bank (and heap_has_bank) moved to bank 24 too; cartrom.s
  assembles cart_get twice (cart_get24 for the reload); gfx.c's XOR
  line moved from bank 19 to 20 for the three names.
  - UNLOADMODULE stops the module first (sound: every sound, as STOP;
    games: motion, CLEARTILES); hires is refused in 640x480.
  - LOADMODULE takes the banks back from the heap (heap_drop_bank:
    nothing may live there after a collection; else error 13, "its
    memory is in use; it loads at start-up unless LOGO.CFG leaves it
    out", the banks given back), reloads them 512 bytes at a time
    through txt_a/txt_b (from LOGO.BNK in the current folder, or the
    cartridge's ROM copy; each bank's signature checked) with
    system.c bank_put (resident), then restores the saved entries.
    After CD, LOGO.BNK may not be in the current folder: the error
    says so (LOGO.PRG's folder isn't remembered).
  - Resident cost of C4: 144 bytes (bank_empty, now used, 70;
    bank_put 40; module_op 22; 3 table entries), C stack room
    2,608 -> 2,456.
  - Tests: tests/loadmodule.lg (host and emulator: the reload is real
    on the X16, a no-op on the host), tests/modbusy.lg (host only, 45
    banks: the heap's growth and the busy case).
- C5 (2026-12-27): guide chapter 28 gains "When memory runs short":
  NODES, freeing lists with ERN, and LOGO.CFG's `leave sound` on a 512
  KB X16 (about 2,000 more nodes; nothing more to gain from the other
  modules there, nor from any module on a larger X16). The guide's
  README entry for chapter 28 says so. Phase C is done; next is phase D.

**Phase D (2026-12-27):** D1, the float helpers, are in
`x16-kit/float/` (float.c, test_float.c, size_demo.c, README), with
`x16-kit/README.md` and `x16-kit/LICENSE` (MIT). The build uses them
from there (Makefile KIT_SRC), so the project and the kit are one copy.
Measured with size_demo.c: 1,700 bytes saved on the X16 (with or
without -flto), 1,879 on the C64, 1,807 on the Atari; both builds print
the same in x16emu. The upstream home is llvm-mos/llvm-mos's
compiler-rt (the library's objects name compiler-rt/lib/builtins/), not
the SDK; offering it is Tim's call (docs/MODULES.md). Next: D2, the
emulator test and profiling tools.

D2 (2026-12-27): `x16-kit/emutest/`: emutest.sh (golden tests),
emubench.sh, emuprofile.sh with trace_profile.py, emushot.sh, and
emutest.h (the markers, the stack high-water marks taken from main.c,
emutest_frame, the $EE end marker); example/sum.c with two tests, run
by `make kit-test`. Settings: the card folder and PRG as arguments,
EMU_INPUT (Logo: TEST.LG), EMU_PREPARE (a program run before each test;
exit 3 skips it): Logo's is tools/emu_logo_prepare.sh, the `; env:`
line and LOGO.CFG. tools/emu_logo_test.sh, emu_bench.sh, emu_profile.sh
and emu_screenshot.sh are now thin wrappers. Changes on the way:
- The stack marker is @@STACK (was @@CSTACK); every line that starts
  and ends with @@ is a marker, left out of the compared output.
- trace_profile.py kept no line-table sequence ends, so code without
  line information (the C library, the compiler's helpers) was counted
  as the line before it; it now shows "function (no lines)". Logo's
  per-line profiles of resident code before this overstated a few lines.
- emutest_frame waits 2 ticks before and after asking x16emu for the
  frame: asked for at once, the GIF could show a screen half drawn.
- emushot.sh has PYTHON= (the PATH's python3 here is PlatformIO's,
  without Pillow; /opt/homebrew/bin/python3 has it).
- Test build only: 14 bytes less C stack room (2,344 -> 2,330;
  emutest_frame and its wait are in bank 20 through test_reports); the
  release build is unchanged (2,456).

D3 (2026-12-27): `x16-kit/banks/`: banks.h (the rules, FAR, FARV,
FAR_WRAPPER, BANKED_ENTRY, BSTR; BANK_GET/BANK_SET settings; plain on
the host), bankload.h (bank_read, bank_check, bank_load; in the header
so constants fold), pack_banks.py (--id: Logo's is LG) and
check_banks.py (settings file: ALLOWED, STACK_TOP, STACK_MIN, AVOIDED,
PAST_END_OK, DATA_FIRST, PAGE_SAFE). tools/check_banks.py and
tools/pack_banks.py are gone; Logo's settings are tools/banks_config.py
(the same verdicts as before on both builds). example/: two banks,
example.ld, build.sh, a test, and a -DBAD build the checker must refuse
(`make kit-test`). Cost: 12 resident bytes (C stack room 2,456 ->
2,444): the kit's read and check each save and restore the bank
register, where Logo's loader did it once; kept, since a kit function
that left the bank changed would be a trap. Those 12 bytes moved
heap_banks across a page in the test build (PAGE_SAFE caught it), so
logo.ld now puts heap_banks at $9EE0-$9EFF and __stack at $9EE0: one
page whatever resident code does, and no room lost (it left resident
RAM). It isn't cleared at start-up; heap.c reads only entries it has
set. Next: D4, the cartridge kit, after the physical card confirms it
(MODULES.md).

First findings (`make bank-inventory`, 2026-12-26): 13.3 KB free in
the 24 code banks, 6.1 KB of it in banks 23-24; groups that could be
modules (sound ~21 KB, games ~13.5 KB, editor ~8 KB, FILL/LABEL 6.4
KB, 640x480 ~4.5 KB, streams/DIR 4.3 KB, debugging 2.3 KB) and the
core's calls into them (the REPL into sound, WHEN and the editor; the
console into WHEN; turtle code into motion and 640x480; loops into
CASCADE, which shares bank 24 with the drums). Audit leads: 3.9 KB of
llvm-mos runtime library resident (six 32-bit divide/modulo routines,
a 64-bit multiply); heap.h's inline helpers copied into 17 banks (~2.6
KB). **C stack room is the tightest limit now:** 1,123 bytes in the
release build, 1,027 in the LOGO_TEST_FILE build (the build fails
below 1,024), so any resident growth breaks `make emu-logo-test`
first; the audit starts there.

Memory audit, 2026-12-26 (C stack room 1,123 -> 3,249 bytes, test
build 1,027 -> 3,155; code banks 13.3 -> 16.1 KB free):
- 2fa1b1b: no 64-bit multiply (num_mul_overflow, bank 2) and no
  signed divmod (fmt_float's digits unsigned): +852.
- core/divide.h: udiv32 umod32 sdiv32 smod32 udiv16 (resident, on
  __udivmodsi4/__udivmodhi4) for every `/` and `%` on variables;
  __udivsi3 __umodsi3 __divsi3 __modsi3 __udivhi3 gone: +914 (banks 4,
  16, 22 smaller too). tools/check_banks.py fails the build if any of
  them, __divmodsi4 or __muldi3 comes back. Benchmarks unchanged.
- numbuf (number.c) shares golden RAM's pbuf with the printer: +241.
- is_tag, is_cons, is_list, is_word, is_array, is_wordlike (heap.c)
  and num_tof (number.c) are one resident copy each, not static
  inline (every source file had its own copy in its bank): 3.4 KB of
  code banks free (bank 2 25 -> 107, bank 7 16 -> 107), +158 resident.
- Start-up failures (no LOGO.BNK, too little RAM) are printed through
  the KERNAL after hal_shutdown: on our console hal_shutdown's clear
  screen wiped them at once, so only READY. showed.
- Left: the FAR wrappers (95, ~24 bytes each, 2.25 KB) want a shared
  trampoline, which is also where phase C's "module loaded?" check
  goes: do them together in phase C. The primitive table (1,656
  bytes) must stay resident (every primitive call reads it). machine()
  (5.8 KB) and heap_init/stack_init (they map banks) stay resident.

PR #1's two fixes, done 2026-12-26: hal_shutdown no longer calls bank
11 when start-up stopped before the banks held code (no LOGO.BNK, too
little RAM: it crashed instead of returning to BASIC; the flag is set
in bank 13's setup.c, so 7 resident bytes); FILES/DIRS/DIR close the
listing when an error comes while it is open (out of space for the
names: CMDR-DOS stayed in the folder and every later listing said "I
can't open file"; tests/dirfull.lg, not in the cartridge run).

Phase B, sound, 2026-12-26: audited (no bugs found). vs_irq checks
VSYNC once for every task (motion_task did again); SEI()/CLI() once in
hal.h (five files had their own); comments put right (BGPLAY's FM
voice, the dispatcher's task list). Checked: golden RAM and bank
numbers agree between the assembly and C, the 25 SEI/CLI sections
pair, every interrupt task saves and restores VERA, PLAY's note text
(at most 511 bytes) fits $0500-$06FF. Grouping, Tim's choice: basic
sound (TONE BGTONE PLAY BGPLAY QUIET, bank 11 with the 60 Hz
dispatcher, the mouse and file positions) stays in the core; the
sound engine (voices, songs, drums, the FM wobble) is one module in
banks 22-24. Option c: CASCADE stays in bank 24 beside the drums until
phase C's trampoline frees resident room, then the boundary is drawn
once. Calls into the engine from outside (each wants phase C's "module
loaded?" check): QUIET, STOP and shutdown (voices_quiet_far,
voices_busy_far), vs_irq's song_task and voice_task. The FM wobble
(x16/lfo.c) moved from bank 21 into 22 (2026-12-26): a direct call
now, lfo.s gone (voicefm.s's fv_rom_write and fv_rom_read are the
same), +22 bytes C stack room, bank 21 (the editor) 311 -> 680 free.

Phase B, motion and games, 2026-12-26: audited motion.c, motion.s,
motion_res.c, when.c, tiles.c, aim.c, lines.c (banks 16-17, the task
in RAM bank 5); no bugs found. Checked: motion.s's sums, sign
extension, sprite address, dot ring (head written last), the WHEN
checks' registers; Cohen-Sutherland and the wrapped line's ranges at
TURTLE_LIMIT; WHEN's conses (node_new roots its inputs); WHEN [beat]
reads sg_beats in golden RAM, so it is safe with the sound engine
left out. Fixed: a comment run together in motion_task; WHEN's "(16)"
message now has a _Static_assert on WHEN_MAX.
DEFTILE's rows (Tim, 2026-12-26): a picture (8 characters, . or space
empty), or a number 0-255 whose prefix says its base, as X16 BASIC:
decimal (60), $ hex ($3C, either case), % binary (%00111100). No
prefix is decimal, so 00111100 is too big; a row of four or more 0s
and 1s without % is an error that says "binary needs %, as in
%00111100" (00000010 would otherwise be ten, silently). +343 bytes in
bank 17 (219 free). Documented (Tim: in before his review, so it
reviews what is there): guide 44-tiles.md, reference 12 (HELP). Later
(Tim): $ and % numbers across the core, once more work is done, so a
number's base shows at a glance everywhere; DEFTILE's are the first.

Phase B, graphics, 2026-12-26: audited fill.c (FILL, FILLAT's flood,
LABEL, FILLED), x16/gfx.c, hal/hires.c, hires_io.h. One bug: in
640x480, SETPALETTE 240-243 went into the entries the mode has on
loan, so PALETTE showed the mode's colour and 320x240 brought the old
one back; now hires_on and hires_saved (resident already) are extern
and colors.c reads and writes the saved colour (tests/hires.lg).
Checked: the flood's work is on the evaluator stack; FILLED's tables
fit txt_a/txt_b (128 two-byte entries each); flat edges skipped (no
divide by 0); spans clip; SETPALETTE resets the dither cache (show_bg
-> load_four). hires_span writes whole bytes plainly even with
gfx_xor, which only lines and trails set: noted there. Grouping, for
phase C: FILL and LABEL are UCBLogo's, so core unless a text-only
profile leaves out all graphics; 640x480 (hires.c, ~4.4 KB in bank 15
with files and input) and FILLED could be a graphics-extras module.
PIXEL in 640x480 gives the slot, 240-243, not the colour drawn with
(the screen keeps slots; WHEN [over] reads the same): Tim, documented
for now (guide 39 and 42, reference 11 and 12), not changed.

Phase B, editor, 2026-12-26: audited editor.c, edbuf.c, edscreen.c,
edhook.c. One bug, losing text: .EDTEXT (F1, F7, F8, F9's round trip)
cut a line longer than a word (255) to fit, EDIT.F7 then failed (Word
too long) and LIB.EDKEY put the cut text back, so the line lost its
end (and its ]): F2 then read an open [ that swallowed END and, in a
test, everything typed after. And the reader (F2) cut lines past 510.
Now ED_OP_READLINE adds ED_LONG when a line didn't fit: .EDTEXT then
leaves the text as it is and outputs [], with "Line n is too long for
this key (255 characters at most)" for .EDIT [] (LIB.EDLOOP.LG stops
on []); the reader says "Line too long (510 characters at most)" in
the editor, the text kept (tests/edit.lg, tools/make_edit_test.py).
Tidied: edbuf.c's clipboard keys (F3 F4 F5), an unused variable,
edhook.c's F-key list. Grouping: the editor is a module candidate
(bank 21, 7.2 KB with edscreen.c; edhook.c's 857 bytes in bank 11 and
edbuf.c's resident 140 go with it); the REPL's calls (edit_op) are the
only way in.

Line lengths, 2026-12-26 (Tim: say so plainly, as people used to
modern formatters expect long lines to be wrapped for them): files are
read the same way, so hal_freadline now adds HAL_LONG (= ED_LONG) to
a line it cut, and the REPL's get_line stops LOAD, F2 and READLIST
from a file with "Line 12 is too long (510 characters at most)",
counting the file's lines (file_line, bank 7 data; LOAD used to run
the cut line, or say "']' missing"; tests/saveload.lg). READWORD and
READRAWLINE: "Line is too long for a word (255 characters at most)",
READCHARS past 255 an error (Tim: silent errors cost hours or days of
tracing, and the only programs are ours; tests/streams.lg). All three
messages are unwind.c's err_too_long_impl (bank 9, behind one far.c
wrapper: resident it cost 199 bytes). READCHAR, READCHARS and KEYP
moved from repl.c to streams.c (bank 10) to make room: bank 7 35 ->
194 free, bank 10 32. On a real X16 a file with a long line is fixed
with EDITFILE (it reads bytes, no line limit): split it, F2 saves and
loads. Documented: guide 04 (how long a line can be; files from
another computer; EDITFILE to fix one), reference 09 (READWORD,
READCHARS), 14 (EDITOR), 15 (LOAD).

FIXLINES, 2026-12-26 (Tim: a way to fix a file on a real X16 with no
PC): lib/LOGOLIB/FIXLINES.LG, `fixlines "name` or `(fixlines "name
n)`, n 20-250. Reads with READCHAR (no line limit), splits each line
past n at a space (never inside |bars| or after \; code parts end
with ~ and the rest is indented 2, comment parts go on a new line
starting with ;), writes name.tmp and copies it back only if a line
was split; 255 characters with no space is an error, file unchanged.
The whole file is rewritten through PRINT, so every line then ends
as PRINT ends it (a CR LF file comes back with plain newlines). Its
own test, tests/fixlines.lg (not library.lg, which matches UCBLogo).
Documented: guide 04, reference 15.

File group audit, 2026-12-26 (streams.c, listing.c's SAVE and DIR,
x16/file.c, filepos.c, dir.c): sound. Fixed: SAVE put output back on
the screen after it, even with a SETWRITE file in use (it now restores
the writer, on an error too; tests/saveload.lg). Comments: streams.c's
error codes were swapped (41 already open, 42 not open, as UCBLogo).
File names are checked once (file_name_arg: 40 characters with the
prefix), so the HAL's buffer limits only guard. A failed write was
never reported (con.c ignored hal_fputc's answer), so PRINT to a file
or SAVE on a full card lost text silently. SETTLED 2026-12-26 (Tim:
option A plus a space check): writes are refused below a 64 KB margin
and CLOSE reports a cut-short file; see "Full card" below and ROOM.
Full card, simulated 2026-12-26 (x16emu r49 with -sdcard, ROM r49's
CMDR-DOS; a 40 MB FAT32 image from macOS, filled to 11 KB free, fsck
clean; a probe PRG writing byte by byte as hal_fputc does): CMDR-DOS
takes every byte; READST is nonzero (01, timeout) on only 5 of 20,000,
the first one among them; CLOSE leaves "20,READ ERROR", not a full-disk
message; and the card is damaged: the new file's entry has its size and
no clusters, and the file already there (FILLER.BIN) has a broken
cluster chain. The next file written is damaged the same way. On an
empty card the same writes are fine, with or without the status read
after opening (as fopen_b does). So reporting can't undo it: to be
confirmed on real hardware (a spare card), and perhaps reported to the
ROM's developers.
Done the same day (Tim: A plus a space check, "so we don't trash
someone's card with data"): Logo never fills the card. hal.h hal_room:
free space from a listing's last line ("150 KB FREE.", room.c, bank
19; "BLOCKS FREE." of x16emu's host folder: no limit), less a 64 KB
margin, in 256-byte pages; hal_fputc counts it down and, once it runs
out, reads it again and then drops the bytes and marks the file;
hal_fopen won't open to write with no room (before "@:" empties the
file: err_cant_open says "Not enough room on the card for x"). SAVE
measures its text first (CON_TO_COUNT) and EDITFILE's F2 checks its
size, so a file that won't fit is left as it was. hal_fclose (now in
dir.c, bank 18) gives HAL_CUT / HAL_WERR, checking the drive's status
after closing a written file; CLOSE, CLOSEALL, NODRIBBLE, SAVE and the
editor report "x was cut short: the card is nearly full" or "Couldn't
write all of x" (core/writeerr.c, bank 20). CLOSEALL, DRIBBLE and
NODRIBBLE moved to prims/closing.c (bank 14; bank 10 was full).
FIXLINES keeps name.tmp if copying back fails, and says so. Host:
LOGO_FREE_KB simulates a card; tests/fullcard.lg (a first line "; env:
..." sets a test's variables; host only, the emulator runner skips it).
On the 40 MB image with 150 KB free (test build, ROM r49): the SAVE
that wouldn't fit was refused with the old file kept, the stream was
cut at 86 KB, and the card ended with 64 KB free and fsck clean (but
for OUT.TXT, the test build's, left open when the emulator was
stopped). Resident cost 225 bytes (C stack room 3,242 -> 3,017).
ROOM (Tim, 2026-12-26: "I can [see] many uses for that"): the KB that
can still be written, after the margin (hal_room_kb, not capped;
no limit: 2147483647); prims/closing.c, bank 14. SAVEL now calls
.SAVE contents "name, SAVE's own code (measured first, quiet), and
EDIT.F9 counts its lines' bytes against ROOM before writing, so
neither cuts the file it replaces. tests/fullcard.lg, streams.lg.
ERASEFILE (Tim, 2026-12-26): a missing file is an error, "File x isn't
there", unless (ERASEFILE "name "quiet), which is UCBLogo's ERASEFILE.
CMDR-DOS can't say: on an SD card (ROM r49) S: of a missing file gives
"01, FILES SCRATCHED,00,00" (count 0), and x16emu's host folder gives
"62, FILE NOT FOUND" but a count of 0 when it does erase one; so
fdelete_b opens the file to read first, as FILEP does. tests/parse.lg.
A file of the cartridge's library can't be erased: it said "isn't
there" though FILES shows it; now (Tim, 2026-12-27) "x is in the
cartridge's library, which can't be changed" (streams.c: on the X16, a
file the card can't erase that still opens to read is the cartridge's,
as hal_fopen tries the card first). "quiet stays quiet for it too, as
it means "erase it if you can". No resident cost; writeerr.c was then in bank 20, with 10
bytes left (moved to bank 9 the same day, below). Checked by hand in the emulator from the cartridge
(a shared test can't: the host would really erase the library file).
LOGOPLATFORM (Tim, 2026-12-26: so programs can tell this Logo from
UCBLogo): "X16, set and buried at start-up as UCBLogo sets it (to
"Darwin, "Windows ...); the host build says X16 too. Reference 14.
make test's last step, tools/check_logofmt.sh, had failed since
afd73ba (tests/edit.lg has a 607-character line, which F7 refuses);
it now skips files with a line past 255. (Its exit status had been
missed: only the counts were read.)
Grouping: files are core; filepos.c sits in bank 11 (BANK_SOUND) and
file.c in 15 with the 640x480 code, so phase C keeps both banks core.

Turtle group audit, 2026-12-26 (turtle.c, graphics.c in bank 4;
turtles.c, tell.c, draw.c, shapes.c, colors.c, screen.c, bits.c in
14): the trig, wrapping, sprites, several turtles and colours are
sound. Fixed:
- Angles: RT, LT and SETH refused past +-8191 (the distance limit), so
  SETH :a with :a growing in a loop stopped after some 800 steps;
  UCBLogo takes any angle. prims/angle.c brings one past the limit
  within a turn, exactly (integers by smod32, floats by integer work
  on their bits); bank 24 (BANK_MORE) as banks 3 and 4 had no room for
  its 589 bytes, to regroup with the turtle in phase C. HEADING within
  1/1024 of 360 shows 0, not 360. tests/turtle.lg.
- Whole numbers in any form: TELL, SETSH, PUTSH's colours, GETSH,
  SETHIRESCOLORS, SETRES and the colour inputs took only a small
  integer, so "2 or 2.0 failed, and 2.0 with "doesn't like 2", which
  reads wrong. table.c's whole_of (resident: arg_int's body) and
  shapes.c's whole_in (bank 14) take any whole number. SETCURSOR still
  takes only small integers (doing it cost 217 bytes in bank 14).
  tests/wholenums.lg.
- A typed line past 510 from a stream (the host, the X16 test build)
  was cut silently, and its open [ swallowed the lines after; it now
  says "Line is too long (510 characters at most)" as LOAD does
  (tests/typedlong.lg). Typing at the X16's prompt stops taking keys
  at the limit, which shows; a beep there could come later.
- HELP: READRAWLINE refuses lines past 255 since the line-length work,
  and eleven of HELP.TXT's paragraphs and group lists were longer, so
  those entries failed. make_help.py now splits them at spaces into
  lines of up to 250, each but the last ending with a space, and
  HELP.LG types such a line without ending it; make_help.py refuses a
  line past 255 (tests/help.lg: HELP "FIXLINES).
Documented: reference 10 (FORWARD's 8191 limit and Turtle out of
bounds, which nothing said; RIGHT and SETHEADING take any angle).
Grouping: the turtle is core (bank 4 with angle.c to join it); bank 14
holds several turtles, shapes, colours, the modes, the bitwise
operations, RERANDOM, LASTERROR and closing.c: to sort in phase C.

Core audit, 2026-12-26 (eval.c read through; the reader, parser,
procedures, CATCH/THROW, WHEN, PAUSE, ERRACT, RUNRESULT, macros,
templates and redefining a running procedure probed with programs run
in both Logos, docs/UCBLOGO.md "Reader and evaluator details"): the
same as UCBLogo but for the differences noted there. Fixed:
- .SETFIRST and .SETBF left the evaluator's cache of parsed lists in
  place, so a changed list ran as it was (as UCBLogo does): they now
  empty the cache (eval_gc_before). tests/arrays.lg.
- A float past the single float's range gave inf or nan silently
  (3e38 * 10, the literal 1e40), where SQRT LN EXP already refuse: now
  "Number too big (about 3.4e38 at most)", code 4, in num_from_float,
  so every path is covered (26 resident bytes). Reference 01 gives the
  ranges. tests/arithmetic.lg.
- bank.h's descriptions of banks 7, 12, 14, 18 and 24 were stale.
Fixed the same day (Tim): the formatters (EDIT.F7, logofmt.py,
logofmt.js) split an array's origin, {a b}@-1, into {a b}@ - 1, which
then fails ("bad array origin"), so F7 could break a program using one
(the check compares the formatters with each other, so it passed). A
minus straight after @ is now a sign in all three; tests/edit.lg (made
by tools/make_edit_test.py) has the case, and fails with the old F7.
A .vsix built before this still has the old logofmt.js.

DONE (2026-12-27): $ hex and % binary numbers in the whole core, with
HEX and BIN, and the guide's section on bits (chapter 36, "Bits: many
yes-or-no facts in one number"). Tim's decisions:
- $80000000-$FFFFFFFF are the negative 32-bit numbers ($FFFFFFFF is
  -1); more than 32 bits isn't a number (leading zeros don't count).
- Hex digits in either case; a minus before the mark (-$10 is -16;
  $-10 stays a word). No underscores.
- Logo's spelling rule as for any number: print "$FF shows $FF,
  print $FF + 0 shows 255, $FF = 255 is true.
- HEX n / (HEX n width), BIN n / (BIN n width) output a word that
  reads back as the number; a negative n shows its 32 bits; width
  1-8 (hex) or 1-32 (binary) pads with zeros.
How: numtext.c num_parse_impl (bank 9) reads the marks, so typed code,
lists, READWORD, "words and array origins all take them; procdef.c
moved from bank 9 to bank 15 (BANK_DEFINE) to make room (bank 9 has
1,602 bytes free after). HEX and BIN are in words.c (bank 3); their
two table entries cost 8 resident bytes (C stack room 2,444 -> 2,436;
the commit said none, wrongly). SETCURSOR's and SETENVELOPE's lists still take only
plain numbers (reference says so; making them take any whole number
cost 217 bytes in a full bank). DEFTILE's own $/% reader (tiles.c
based()) is gone: its rows are read by num_parse like every number
(2026-12-27, 17 bytes back in bank 16), keeping its messages and its
"binary needs %" rule. Typing -2147483648 gives
-2147483520, as 2147483648 is past the whole numbers and read as a
decimal (about 7 digits); $80000000 is exact. tests/bases.lg.

DONE (2026-12-27; Tim asked 2026-12-26): the PC formatters,
tools/logofmt.py and editors/vscode/logofmt.js, split a line past 255
characters (F7 refuses one) into lines of at most 250, as FIXLINES
does: at spaces outside |bars| and not after a backslash, each but the
last ending with ~; a comment goes on in a line starting with ;. Each
new line gets the indent F7 gives it, so F7 leaves the result as it is
(checked with tools/check_logofmt.sh on a split file). A piece too long
for any line stays, with a warning (past 510: LOAD refuses it); the
VS Code extension shows the first as a warning message. Lines of 255
or less format exactly as before. tests/edit.lg and tests/typedlong.lg
keep their long lines on purpose: don't run the formatter on them.
Grouping: a games module would be motion.c, when.c and tiles.c (10.9
KB, two banks, and motion.s in bank 5); lines.c (WRAP and WINDOW
lines, FILLED) and aim.c (TOWARDS is UCBLogo's) are core and need 4.5
KB of core bank room, which none has: like CASCADE, drawn in phase C.

**2026-12-25 (instruments of your own, Tim):** `SETINSTRUMENT voice [26
numbers]` loads a patch in the ROM's format (hal.h fmv_own, a buffer in
bank 22 that ym_loadpatch reads with C clear, x16/voicefm.s
fv_rom_own); numbers or numeric words, each 0-255, a bad member named
in the error. LOGOLIB PATCHFILE / PATCHNAME (and LIB.PATLINE: autoload
names stop at 12 characters) read line n of a patch file with
SETREADPOS: 137-character lines, 26 numbers of 4 columns and a 32-column
name, comments after the last. tools/fmpatches.py writes one from a
WOPN bank (libOPNMIDI; OPN operators copy to the YM2151 bit for bit and
in the same register order, SSG-EG dropped) or an OPM (VOPM) file, with
General MIDI names for unnamed instruments and --notice for the bank's
licence. No bank is included (Tim: people add their own); fmmidi, the
first converted (from libOPNMIDI's fmmidi.wopn, whose modulator levels
Wohlstand raised by 24 for real chips), sounds right in x16emu: the
ROM's flute loaded as a list records the same spectrum as by number
(harmonics within 0.1 dB). Bank 22: 7121 of 8188. tests/fmpatch.lg.
Not yet heard on real hardware. INSTRUMENT takes a list too (Tim,
2026-12-25): moved to bank 22 as SETINSTRUMENT on voices 24 and 23
(fmv_instrument / fmv_own_load), so PLAY's and BGPLAY's voices keep
their pan and wobble as SETINSTRUMENT's do (fm.lg's sound checksum
now counts those registers); "chosen" is fm_chosen in golden RAM
($04F0), as PLAY (bank 11) reads it; bank 11 7689, bank 22 7350, C
stack 1147 (test build 1051). Before, a SETINSTRUMENT 24 [...] was
replaced by the piano at the first PLAY unless INSTRUMENT came first.

**2026-12-24 (SETSPLIT and LASTERROR, Tim's choice of options 1 and 2):**
errors in programs that draw scrolled out of the 5-row strip before they
could be read. `SETSPLIT rows` (1-29, 5 at the start, doubled in
640x480; prims/screen.c bank 14, x16/console.c screen_split_rows lays a
strip that is showing out again, clearing the tile rows it grows into)
and `LASTERROR` (the last error the prompt printed and its line, printed
again; caught errors aren't kept). LASTERROR's text is kept in bank 19
behind pause_op (ERR_KEEP from the REPL, ERR_SHOW): a wrapper of its own
cost 39 bytes of resident RAM and left the test build's C stack at 1018
(< 1024). Resident cost 20 bytes: release C stack 1153, test build 1057.
tests/setsplit.lg. Seen working on screen by Tim (2026-12-25).

**2026-12-24 (the language reference and HELP, Tim's decisions):** all
the groups at once; help reads companion files: on the cartridge they
stay on the SD card (LOGOLIB/HELP.TXT and HELP.IDX), as the cartridge's
own files have no SETREADPOS (adding it took about 330 bytes that code
bank 15 doesn't have, and resident code would cost the C stack 95); HELP at the prompt as well as F1 in the
editor; text wraps as the screen does, but code and output in examples
fit 40 columns (make_help.py checks); no keyword search: online docs or
a wiki will do deeper searching, HELP is for beginners and for
remembering the syntax of something like COND or MAP. Built:
docs/reference/01-15 (every primitive and library procedure but the
internal dot ones: .edit .edlines .edtext .load .polystart .polyend
.voicelevel); check_guide.py runs their examples too; tools/make_help.py
writes lib/LOGOLIB/HELP.TXT (46.5 KB, plain ASCII) and HELP.IDX (7.6 KB:
a list of 28 offsets by first letter, then name / "offset lines"
pairs), remade by make when the reference changes, and `make test`
checks they are up to date; LOGOLIB/HELP.LG (HELP, reading one letter's
names with SETREADPOS); LOGOLIB/EDIT.F1.LG (the word at :ED.COL, which
LIB.EDLOOP now takes from .EDTEXT's new third member, the cursor's
column, from editor.c's req_col); parse.c: a procedure with optional
inputs may end a line without them. tests/help.lg; tests/edit.lg's F1
case now shows HELP.

**2026-12-24 (ERASEPATTERN, Tim):** `ERASEPATTERN "name` and
`ERASEPATTERNS` free patterns' room in the store; either stops a song
playing first (the simple rule kept song.c small: bank 23 must leave
2 KB for patterns). Patterns stayed through LOAD, so after
holynight.lg (1979 bytes) kitdemo.lg had no room; both demos now start
with ERASEPATTERNS. song.c: take_out (shared with PATTERN's replace,
now through the resident memmove), pat_size, op_erase; int_of now
compares 16-bit values, which saved more than the new code took: bank
23 is 6071 bytes (was 6100), so the store is 2117 bytes (was 2088).
tests/erasepat.lg.

**2026-12-23 (the drum kit, Tim's decisions):** FM drums from the ROM
(ideal for a wavetable card later), loaded onto free FM voices first
and swapped only when there aren't enough (approach C); names for the
common drums and drumNN for the rest; SETDRUM to move one to another
voice (a PSG hi-hat, say); several hits a step; a pattern marks its kit
with `kit` in place of a voice. Built: prims/drums.c (bank 24, also the
sound engine's one copy of pitch.inc now, so banks 22 and 23 have more
room), song.c's kit tracks (a hidden track on KIT_V per drum a step
can hit), voiceirq.s's ekit (SETDRUM's voice, or the ROM drum's slot
loaded onto a kit channel: kit_pool, round from k_rr, skipping ones hit
this frame), x16/voices.c's kit_data (copied with ym_setdrum through
channel 7, put back after) and kit_back (a channel the kit used gets
the ROM's copy of its registers back before Logo uses it). Checked:
tests/kit.lg on host and x16emu; a recording of the emulator's audio
has the kick low (606 Hz centroid, 0.44 s), the hat bright (16 kHz,
0.06 s), the snare a crack (9 kHz), two hits in a step sounding
together, [kick 20] 33 dB quieter, all on their frames. Not yet heard
on real hardware. Later: MIDI out sends a kit's drums as their General
MIDI notes on channel 10; a wavetable card needs no patches at all.

**2026-12-22 (editor items from Tim):** Tab puts spaces to a multiple
of 2, the indent EDIT.F7 uses (editor.c). EDIT.F7 spaces operators
outside [ ] and { } (inside, 5+2 is one word of data, in UCBLogo too),
keeps a minus that belongs to what follows (after a space with
something straight after it, after ( [ { or an operator, in 1e-5) or
comes straight after ) (here `(2)-1` reads as 2 and -1, UCBLogo's as
1: not changed, so F7 keeps either meaning), skips quoted words and TO
lines (`to a-b` names a-b), and puts a space before a ~ at the end of
a line. AND and OR evaluate both inputs, so tests that guard ITEM or
LAST are nested IFs. Not faster or slower: 15.5 s for 30 lines of
worm.lg at real speed. Found: EDIT.F7 (old and new) runs out of nodes
on 80 lines of worm.lg, a fixed limit (also at 2 MB): to investigate.
CHOOSE.FILE: Up/Down move just the marker (SETCURSOR, 16 ms; a whole
redraw is 294 ms), typing narrows the names already shown, and the
redraw walks the list with BUTFIRST instead of ITEM. Still to ask Tim:
what "doesn't work in all graphics modes" looks like. EDPS/EDALL were what he meant by opening all procedures: now in guide
chapter 4, with EDITALL as EDALL's long name (2026-12-23). CHOOSE.FILE
pages on at the edge, keeping one line. In SPLITSCREEN or FULLSCREEN it switches
to TEXTSCREEN and back (SCREENMODE, UCBLogo's, added for it). (2026-12-23) Fixed: SELFTEST.PRG links again (console.c's ed_parked
and BGPLAY's .bank11 queue left out of it), and tests/edit.lg's "stack
too deep": intern kept a 256-byte lower-case copy in its frame and is
recursive, so every quoted or capitalised word put it on the C stack
(1104 -> 383 bytes for edit.lg; print "a 670 -> 152).
F7's "Out of space" on long programs was a GC bug: words_gc_mark marked
the word table's cells (node only), but finish_overflow follows every
marked node's fields, so whenever marking overflowed its stack every
word in the table was kept, garbage too; F7 makes thousands. The cells
are now marked in words_gc_prune (tests/gcwords.lg). 80 lines of
worm.lg now format at 512 KB too. Speed, same 80 lines: 57 -> 47.8 s
(str_copy/str_eq map each 4-byte chunk once: ITEM, COUNT, FIRST about
20% faster, 110 resident bytes; F7's ordinary characters take a fast
path; only lines starting t/e/. look for TO/END). F7 is still ~11 ms a
character in Logo: much faster would need it in C. Tim (2026-12-23):
leave F7 in Logo for now.

**2026-12-22:** FOREACH on arrays (Tim: an extension; UCBLogo refuses
them). loops.c turns an array input into a list of its members as
FOREACH starts (array.c array_to_list_impl, shared with ARRAYTOLIST,
through a far.c wrapper: bank 8 had no room for the loop), and `#`
counts from the first input's origin, so `foreach :a [setitem # :a
...]` works for arrays from 0 too (f8, free in FOREACH's frame; MAP ...
use it to collect, and still refuse arrays). tests/loops.lg, guide 29,
UCBLOGO.md. Found on the way: `make x16`'s SELFTEST.PRG doesn't link
(edit_hide, ed_parked undefined), already so before this change.

**2026-12-23 (evening):** sound engine stage 2, songs. Tim's choices:
a step is a quarter beat, NEXTPATTERN (not NEXTSECTION), BEATNUMBER and
CURRENTPATTERN for the position, a bank of its own (minimum RAM 320 KB;
unloading parts of Logo for users who want less is a later talk).
prims/song.c in a new code bank 23 (BANK_SONG), its primitives as stubs
in bank 22 (prims/voices.c) through a resident song_op (far.c): the
table's 4-bit bank field has no code left. PATTERN compiles the lists
into a table (2 bytes a step) in the store after bank 23's code
(logo.ld __song_store, 2.5 KB in the test build); x16/songirq.s plays
it from the dispatcher (bank 23 mapped before 22) and hands notes to
voice_task through golden RAM ($04A0-$04E5: sg_on, sg_beats, a 16-note
mailbox), so neither bank calls the other. The player's state is
defined in songirq.s so SELFTEST.PRG links; song.c's song_tick is the
host's copy, step for step. The voices' envelopes are now kept ready
(hal.h voice_shape) so the interrupt starts a note without dividing.
WHEN [beat] in when.c; bank 17 was full, so pause.c moved to bank 19.
pitch.inc is included by voices.c and song.c (a copy in each bank).
Resident +93 bytes (12 primitive table entries and song_op).
Two bugs found on the way:
- stage 1's "write the volume next frame" marker was $FF, which is
  also full volume on both speakers, so a default note's volume was
  never written: now V_REWRITE ($01, never a real value).
- LTO merged song.c's pitch tables with voices.c's (and its key-code
  table with BGPLAY's), so bank 23 read bank 22's addresses: tables
  shared across banks need a section of their own. tools/check_banks.py
  now fails on banked code reading another bank's data.
Not done yet: a drum-kit voice. FADE and the LFO: below.

**2026-12-23 (evening):** a step's own volume and notes held across
patterns (Tim). A step `[pitch volume]` (0-63) plays that much below
the voice's volume: PSG peak and sustain lowered by d = 63 - volume
(the VERA volume steps are logarithmic, so lowering is the same at any
level), FM carriers' attenuation raised by d. A pattern with any
volumes stores 3 bytes a step (pd_w), the rest 2; the mailbox notes
are 4 bytes (golden $04A0-$04E5). FM levels: the ROM can't be called
from the interrupt, so voiceirq.s writes the carriers' TL registers
itself (fv_put): fmv_levels, from the PLAYSONG and LOOPSONG stubs,
reads each instrument's TLs and connection from the ROM's copy, which
leaves the attenuation out (checked in X16 BASIC: FMVOL 42 left the
copy at 0 and the cooked read at 21); fm_cur is what the chip has, and
NOTE puts SETVOLUME's back through the ROM first if a song left it
different. At a pattern's end only the voices the next pattern lacks
are let go; the song's end lets all go. .VOICELEVEL takes FM voices
(their volume while sounding), for tests. Not heard by Tim yet: the
FM TL writes are only checked through fm_cur. (Tim: all work.)

**2026-12-23 (night):** FADE 60ths (Tim). songirq.s steps fd_acc by
(63 * 256 - so far) / 60ths a frame into golden sg_fade ($04E6); the
voices mark a song's notes (v_song, fm_song) and voiceirq.s takes
sg_fade off a PSG level as it writes it, and adds it to an FM note's
attenuation (fm_na), rewriting the carriers when it changes (fm_fade,
fm_set). At the end the pattern's voices are cut (a let go with d $FF:
silent at once, as a release would sound at full volume once sg_fade
is back to 0) and a song waiting starts; while fading, a waiting song
doesn't start at a pattern's end. NOTE clears its voice's mark. Bank
23 was 40 bytes over its 2 KB pattern reserve: step_of and int_of
noinline (LTO had inlined them) brought it to 6106 bytes. Resident: 11
bytes (FADE's table entry). (Tim: works.)

**2026-12-23 (late night):** SETWOBBLE, SETVIBRATO, SETTREMOLO (Tim:
only what the chips do, so FM voices only, through the YM2151's LFO;
the overall depths fixed until people ask; SETWOBBLE for non-experts,
to be aliased if wanted). Code: x16/lfo.c and lfo.s in bank 21
(BANK_LFO: 22 had 468 bytes, 19 overflowed in the test build), one
resident entry far.c fmv_lfo (hal.h FMV_*); argument checks stay in
bank 22's prims/voices.c, which had the helpers. Speeds are whole
numbers 0-52 through a 53-byte LFRQ table (hal.h FM_WOBBLE_LFRQ, from
MAME's (16 + low) << high, 52.9 Hz at 255): decimals and the shifts
cost ~500 bytes. Measured in x16emu (-wav, pitch and level tracks):
speeds 5 and 2 exactly; vibrato 5 is 417-465 Hz about 440; tremolo
at AMD 127 swung 23/46/70 dB (a chop), so AMD is 42: 7.4 and 14.9 dB
measured for 1 and 2. PMD stays 127. Logo owns each channel's PMS/AMS
($38+ch): written after every instrument load (fmv_instrument, and
fm.s's PLAY patch load writes 0), as some ROM patches have their own
(channel 3 and 4's defaults have PMS 6, ~4 semitones). ym_write is
$C08A (checked in BASIC). Space: the test build had only 22 bytes of C
stack room over STACK_MIN; regained by putting main.c's test reports
in bank 20 (con_putu had been taken out of line into resident RAM by
their second call) and a resident snd_sum_byte with snd_sum_regs in
bank 11 (test build room now 1163). Resident cost in release: 34
bytes. Bank 22 has 199 bytes left in release, 35 in the test build:
the next voice feature needs code moved out of it first.

**2026-12-23 (later still):** code bank 24 (BANK_MORE; Tim chose it
over shuffling banks 19/20, which would have left bank 19, the
primitives' names, room for about 8 more): CASCADE moved there from
22. Bank 22 now has 2141 bytes free (release), bank 24 about 6.2 KB.
Minimum RAM 328 KB (MIN_BANKS 41); on 512 KB the heap is 31 banks
(31744 nodes), not 32; gc-stress LOGO_BANKS 44. The "needs at least"
message and README said 304 KB, stale since bank 22: now 328.

**2026-12-23 (later):** FM voices, Logo's 17-24, behind hal.h fmv_*
(MIDI note + 64ths of a semitone, so MIDI voices can share it).
prims/voices.c: arg_pitch now parses into pt_hz or (pt_s, pt_o);
psg_word and fm_note turn that into a PSG word or a MIDI note (Hz
through the oct8 table, a fraction by one 16-bit divide, already
resident). SETINSTRUMENT. x16/voicefm.s calls the ROM audio bank from
bank 22 (fm.s's save area; ym_write disables interrupts per register,
so the task's own key offs can't split one); voiceirq.s counts timed FM
notes down and writes the key off itself (fv_put). Test builds read the
ROM's YM shadow (ym_read) for the checksum, so the host computes the
key codes too. PLAY on channel 7, BGPLAY on 6 (hal.h, sndirq.s FM_CH).
The ROM's default instruments differ per channel (piano, e-piano,
vibraphone, fretless bass, violin, trumpet, bottle, pad for 0-7), so
voices 17-22 start with those, and PLAY and BGPLAY load the piano on
first use (sound.c play_patched) until INSTRUMENT.
Bank 22 6348 of 8188; resident +8 bytes. Not heard by Tim yet. Not
done: FM vibrato and the LFO, drums as a kit (instruments 128-162 are
there one at a time), loading patch files (ym_loadpatchlfn).

**2026-12-23:** sound engine stage 1 started (Tim agreed the commands
and the MIDI plans, docs/guide/PLAN.md). Code bank 22 (BANK_VOICES;
minimum RAM 312 KB, gc-stress LOGO_BANKS 41): prims/voices.c (SETWAVE
SETPULSE SETVOLUME SETPAN SETENVELOPE NOTE NOTEON NOTEOFF VOICEP
.VOICELEVEL), x16/voices.c (state in bank 22, C side) and voiceirq.s
(voice_task, called by vs_irq with bank 22 mapped after the bank 11
tasks); the host steps the same arithmetic in hal_wait_ticks. hal.h
voice_* is the portable interface FM and MIDI voices will use. The
table's 4-bit bank field: 9 means bank 22 (BANK_PRIM_22, as 1 means
17); prim_call has one FAR for all. CASCADE moved from bank 19 to 22
(19 overflowed with the new names). TONE now voice 16, BGTONE 15.
Resident cost 120 bytes (C stack room 1570 -> 1450): watch for LLVM
turning a loop or a uint8 division into __udivqi3 (92 resident bytes),
and wrap literal words in BSTR. Not yet heard on the X16 by Tim. Next:
FM voices behind the same calls, then stage 2 (patterns, songs).

**2026-12-21:** BGPLAY: PLAY's notation worked out in C (sound.c
p_bgplay) and queued as YM2151 key codes in a 128-entry ring in bank 11
(sndbank.c fmq_*); the 60 Hz dispatcher's new fm_task (sndirq.s) plays
it on FM channel 1, writing the chip directly (the ROM's ym_write turns
interrupts off, so the two can't interleave). Each note is let go on its
last tick so repeats are heard. INSTRUMENT now loads channel 1 too;
without one BGPLAY loads patch 0. QUIET/STOP and SOUNDP cover both
queues. Built as the first piece of the engine's FM voice layer. Watch:
a divide in bank code pulls a runtime routine (`__udivqi3`, ~100 bytes)
into resident RAM, and LLVM turns a subtract loop back into one; the
octave is folded with single tests instead. Bank 11 now has 363 bytes
free in the test build, so the sound engine starts in a new bank 22.
Tim wants the full engine (stages 1-3) by 2026-12-24 for a Christmas
demo.

**2026-12-20 (late):** sound engine decisions and the ZSMKit check are in
docs/guide/PLAN.md, with the editor milestone scoped. F6 Find is done:
the full-screen editor (editor.c, edscreen.c) moved from bank 11 to bank
21 to make room, which leaves bank 11 (the sound bank) 5 KB free for the
sound engine. Then file positions (x16/filepos.c, with its .bank11.data tables) moved from 21 to 11, so the release build has bank 21 1,823 bytes free for the editor and bank 11 3,383 for sound. The find text sits at the end
of the clipboard's bank (the clipboard is 40 bytes smaller). Find always
ignores case for now; following CASEIGNOREDP, as the plan says, would
need the setting passed in. Not yet seen on screen by Tim: the find bar
on the X16. Then file positions moved to bank 11 (their .bank11.data tables
needed logo.ld's bank 11 line to take .data). Then the round trip: F1,
F7, F8 leave the editor with the key's number; EDIT.LG's .EDIT.LOOP runs
EDIT.F1/F7/F8 (text as a list of lines, cursor line) under CATCH, puts
the result back with .EDLINES (prims/edhook.c, bank 11) and reopens with
.EDIT []. Every ED*/EDITFILE form goes through .EDIT.LOOP. The editor's
ten far.c wrappers became one, edit_op (editor.h macros), which paid
for the new primitives and left resident code 100 bytes smaller. Test
build bank 7 has only 44 bytes free. Then F8: EDIT.F8.LG and CHOOSE.FILE.LG (library; the
chooser skips redrawing while KEYP, so typing ahead is quick and the
test output doesn't list the disk). Round-trip helpers are LIB.EDLOOP.LG
(lib.edloop, lib.edkey: autoload names are at most 12 characters); an
EDIT.Fn that isn't there is found by its "I don't know how to" error, so
library ones autoload. Not seen on the X16 yet: the chooser's screen.
Then F9 Save As (EDIT.F9.LG; CHOOSE.FILE's optional
"new" input offers the typed name; asks before replacing). The key
line leaves out F1 and F7 until they work (with F9 it was 82 columns).
FULLSCREEN now stays while the prompt waits, until the first key
(console.c con_readline_impl), not as UCBLogo. Next: EDIT.F7 (the
formatter), then F1 after the reference; or sound.
Then F7: EDIT.F7.LG re-indents (2 per TO body and per open [ or {, a
leading ] or } comes back out), collapses spaces, keeps bars, comments
and backslashed characters; one line in, one out. Slow on the X16 for
long texts (Logo, a character at a time); speed it up only if it hurts.
While any EDIT.Fn runs, the editor screen stays up with "Working,
please wait..." (Tim: F7 looked like a crash); editor.c ed_parked
marks it (not ed_up: the editor reads its own keys through con_poll,
so testing ed_up hid the editor at its first key, 7ef4499, and EDIT
showed nothing; the test builds read keys from a file and can't see
that), and console.c con_putc/con_poll bring the console back
through edit_hide (its own far.c wrapper: going through edit_op made
llvm-mos count ed_run's locals on every print's path, 234 bytes).
Cartridge fixes: F8/F9 failed there because a DIRS or FILES listing
that finds nothing left an error status unread, and the next listing's
open read it as its own (x16/dir.c dir_close_b now reads it; a general
bug, hidden in the disk tests because a folder path sends CD first,
which reads the status). setup.c also reads the drive's power-on status
once at start-up, as a precaution for the cartridge. Note: three
earlier cartridge runs today printed nothing and were wrongly taken as
passes (a pipe's exit status is tail's); check for the summary line.

**The guide's plan: docs/guide/PLAN.md** (agreed with Tim 2026-12-20).
Seven parts (pictures and sound; words and lists; finding and fixing
mistakes; advanced programming; advanced graphics; advanced sound;
game programming) plus a "Logo by example" reference, the tooling they
need, and two code milestones: **advanced file access before part 4**
(OPENUPDATE, READPOS, SETREADPOS, WRITEPOS, SETWRITEPOS, binary-safe
reading) and **the sound engine before part 6** (several voices, a
background tracker, ZSM playback (deferred until after the first public
release, Tim 2026-12-23), portable split for SID or MOD ports;
design with Tim first). Parts 1-5 written (chapters 1-46, 2026-12-20);
Tim is reviewing part 2. The advanced file access milestone is done
(below); next in the plan: the sound engine design, with Tim, before
part 6.

*Part 5's tooling (2026-12-20):* check_guide.py keeps 640x480 screens
at their size (320x240 ones doubled); `<!-- picture: NAME turtles -->`
keeps the turtles visible. The host's LOGO_SCREEN picture now draws
the real sprites (turtle and triangle images from
assets/sprites/TURTLES.BIN, PUTSH shapes) and the tiles (the host
keeps the text layer's tile cells and glyphs), as the X16 shows them;
neither appears in 640x480. *PENREVERSE:* every reversed turtle line
leaves out its first pixel (GFX_XOR_TAIL, as moving trails did), so
shapes keep their corners; `fd 10 bk 10` leaves the two ends
(tests/penmode.lg, UCBLOGO.md).

*READLIST and open parentheses (fixed 2026-12-20, found writing chapter
38):* a line with an unclosed `(` made READLIST carry on reading the
next lines into the same list (`2 + (3` swallowed everything after
it). Only `[`, `{` and `~` carry a READLIST line on now, as in
UCBLogo; typed instructions still continue over an open `(`.
read_instruction takes a `data` flag (repl.c). Test in compat.lg.

**File positions (2026-12-20): the milestone before part 4.**
OPENUPDATE READPOS SETREADPOS WRITEPOS SETWRITEPOS (prims/streams.c;
HAL hal_ftell/hal_fseek and mode 'u'). X16: OPENUPDATE opens ",S,M";
positions use CMDR-DOS's "P" and "T" commands on the command channel
(x16/filepos.c, new **code bank 21**; minimum RAM 304 KB, gc-stress
LOGO_BANKS 40). CMDR-DOS (and x16emu) close a file's channel once its
last byte is read, so filepos.c keeps each file's name and mode and
opens it again before a seek or tell; a seek at or past the end sets
at_eof (the ROM's DOS gave a stray byte there, x16emu none). READCHAR
is now binary-safe (no CR->LF); READLIST/READWORD and the editor take
CR, LF or CR LF as a line end (the X16 used to make CR LF two lines).
tests/filepos.lg passes on the host, x16emu's host folder, and the
ROM's own DOS on a FAT32 SD card image (hdiutil create -fs "MS-DOS
FAT32" -layout MBRSPUD; x16emu -sdcard; see the open checks). Room:
bank 15 was full, so hires.c's dist() is kept out of line (it was
inlined three times); the mouse/joystick moves tried on the way didn't
fit. Writing a file read to its end reopens it first (hal_fputc asks
its position), so the bytes go on the end instead of being lost; that
cost resident RAM (test build C stack room 1424 -> 1366). FILE? is
still missing (bank 7 had no room for the autoloader to map a trailing
? to P).


**Part 3 (2026-12-20):** chapters 21-28. check_guide.py gained
```logo error blocks (must stop with an error; the message is part of
the output), ERRACT reset before every block, and typed lines after a
PAUSE prompt ("spiral? show :size"). Chapter 28's TIMEIT numbers were
measured on the emulator at real speed (not checked automatically;
remeasure if the interpreter gets much faster). Not yet seen on the
X16: the PAUSE prompt after an ERRACT pause is assumed to show the
procedure's name ("oops? "), as for PAUSE.

**Started 2026-12-19: the beginner's guide** (Tim: examples and a
beginner's guide, graphics and sound first, drawing on the C64 Logo,
KWWC Commodore Logo and TRS-80 Color Logo manuals in
/Volumes/Travel SSD/ebooks/Lisp/Logo; audience older kids up to adults;
in the repo first, then a published copy). docs/guide/README.md and
chapters 01-07 (first steps, turtle, REPEAT, procedures, inputs, colour,
sound). Text is new: the manuals gave the order of topics only (the
TRS-80 manual forbids reproducing any of it). tools/check_guide.py
(part of `make test`, also `make check-guide`) runs every ```logo block
of a chapter in one host session with an ERRACT marker, makes the
pictures (<!-- picture: name --> after a block; host LOGO_SCREEN, 2x
PNG, turtle hidden) and examples/guide/NN-name.lg from the TO blocks.
Not checked: how the sound chapter sounds (host is silent) - try it on
the X16. Chapters 08-11 followed the same day (where the turtle is,
chance, recursion, many turtles): part 1 is complete. Next: words and
lists (part 2).

Web copy (first draft, 2026-12-19): artifact "Learning X16 Logo", slug
1e38f382-a629-4bf2-b7c9-0376f7df2a19, private to Tim until he shares it.
`python3 tools/make_guide_page.py` builds build/guide-page (index.html
from the markdown, img/ copied); republish those files to that slug
after the guide changes. (Replaced 2026-12-30 by GitHub Pages, both
guides: see Resume here.)

**Done 2026-12-19: EDITFILE** (Tim, after using DRIBBLE to make a
STARTUP.LG and having to edit it outside Logo: "so Logo is
self-contained and user-friendly"). lib/LOGOLIB/EDITFILE.LG runs
(.EDIT "name "file); repl.c p_dotedit's file mode reads the file into
the editor's text and, on F2, writes it back before reading it as LOAD
does. The name is kept in bank 7 data (ed_fname) and copied to txt_b for
hal_fopen. The byte loops are editor.c ed_load / ed_save (bank 11: bank 7
was 101 bytes over). memcpy, not strcpy: strcpy pulled 59 bytes of libc
into resident RAM. Resident cost 45 bytes. DRIBBLE stays as UCBLogo's
(a transcript: the prompt and NODRIBBLE go in). tools/make_edit_test.py
was stale since the key reorder (ef43fa5 edited tests/edit.lg by hand);
fixed, and it generates the committed test again plus EDITFILE cases.

**Done 2026-12-19: three small things** (Tim). (1) SORT follows
CASEIGNOREDP: loops.c looks it up before each sort step into the
resident sort_fold (bank 18 was full); text_cmp compares the words as
written when it is false. (2) CSEQ in the library (from Tim's ASEQ in
build/x16/sort.test.logo, renamed as he asked). (3) STARTUP.LG next to
LOGO.PRG is loaded with (LOAD "STARTUP.LG "QUIET) before the first
prompt (repl.c; the flag is static: a local set after setjmp isn't
reliable once an error longjmps back, and an error in the file looped).
The file name is copied to txt_b first: hal_fopen runs with bank 15
mapped and couldn't see a BSTR in bank 7 (the host worked, the X16
didn't find the file). Checked on x16emu with a STARTUP.LG in the root.

**Done 2026-12-19: SETSCRUNCH and SCRUNCH** (Tim: "Do scrunch, then we
will work on a few other things before more language extensions").
prims/scrunch.c (bank 20) holds the factors and converts the resident
pair sc_xy in place (scrunch_op SC_IN / SC_OUT / SC_PIX); positions stay
in screen units as in UCBLogo. Hooks: turtle.c turtle_aim_impl (now
outputs into sc_xy: FD, BK, SETSPEED and turning while moving),
turtle_setxy, user_pos (turtle_x, turtle_y, turtle_pos_of: TOWARDS and
DISTANCE), motion.c SETVELOCITY / VELOCITY / SPEED, input.c MOUSEPOS.
tests/scrunch.lg. Resident cost about 110 bytes. MOUSEPOS's pixel conversion
is scrunch.c pixel_pos (bank 15 was full in the test build); macro_check
and goto_jump moved to prims/flow.c (bank 6) to make room in bank 20. Lessons: passing pointers to
locals and copying fix16 through them cost ~200 bytes a bank on the
6502; resident cells were far cheaper. Float maths in banked code is
only calls (the soft-float helpers are resident); a 32-bit integer
version of the conversion was three times the size.

**Done 2026-12-19: TAG and GOTO** (Tim). TAG is a command that does
nothing (misc.c p_tag); GOTO is CTL_STOP variant 1: eval.c calls
goto_jump (prims/redef.c, bank 20), which finds the TAG call tree in the
running procedure's parsed body, undoes loop and CATCH frames
(unwind_to fp), resets rp from the frame (a GOTO out of REPEAT left a
stale rp: REPCOUNT read the dead loop) and pushes the body from the TAG
as [rest][K_SEQ_STMT]. Resident cost 51 bytes (a first version kept the
work in the machine: 95). tests/goto.lg; differences in UCBLOGO.md.

**Done 2026-12-19: macros** (Tim: "start on macros").
`.MACRO .DEFMACRO MACROP MACRO? MACROEXPAND`, tests/macros.lg (output
as UCBLogo's but for the differences in UCBLOGO.md).
- *How:* a macro is a T_PROC with PF_SLOTS but not PF_RUN (obj.h
  PF_MACRO, is_macro_flags); proc_define takes the flag (pf), so
  same_inputs makes a change to or from a macro bump defgen. The
  machine's dispatch pushes K_MACRO before user_call; when it pops,
  prims/redef.c macro_check (bank 20) checks the output and drops
  finished RUN lists below ([NIL][K_SEQ_RUN]), and the output is RUN:
  constant space for a macro calling itself last. MACROEXPAND is CTL_RUN
  bank byte 3 (cond.c): it sets macro_skip, the macro whose next call
  doesn't push K_MACRO; errors (catch_error), THROW and a pause reset
  clear it. `.macro` lines go through repl.c define_procedure (TO).
- *Resident cost:* 71 bytes (16 the table's four entries). A first
  version cost 303: list_trees was copied into the new function and an
  NIL store in err_begin went into each of its 11 inlined copies.
- *Backquote* (Tim: "Add backquote"): lib/LOGOLIB/BACKQUOTE.LG, our own
  code from the manual (UCBLogo's library is GPL); repl.c autoload maps
  `` ` `` to it and make_lib_index.py lists it as `` ` ``.
  tests/backquote.lg. CSLS pascal (compile and run a Pascal program),
  plot and streams now run as in UCBLogo.
- *Fixed for pascal:* barred words were split again when run
  ("|(| -> " and (): reader.c marks words read with bars WF_BARRED (the
  last free word flag) and runparse keeps them whole; FOR took :n-1 as
  the variable n-1 (loops.c plain_colon). tests/compat.lg.

**Done 2026-12-18: speed, first part** (Tim: "work on the speed
backlog"; his test program builds 1000 random 5-letter words with
CASCADE, PICK on an array and SE). Measured on x16emu at real speed:
- *CASCADE in C* (prims/cascade.c): 27 ms a round in Logo, 2.4 ms now
  for `cascade n [?] x`. It needed more room than bank 18 had (2.2 KB),
  so it has a new **code bank 19**: stack and heap move up one bank
  (heap ends at bank 59 of a 512 KB X16's 64; minimum RAM 288 KB).
- *Allocation in assembly* (raw_x16.s node_new, cons): a cons took
  ~1,000 cycles, of which node_new and alloc_raw were ~700 in C; now
  ~200. REVERSE of 1000 items 139 -> 77 us per cell; every list,
  word and number built gains. The collection path calls heap.c's
  node_alloc_low with the handles in nn_roots (tests/alloc.lg). The C
  node_new was big: C stack room 1,731 -> 1,878 bytes.
- Tim's program, 100 words: 33.7 s -> 22.0 s. Most of what is left is
  his MAKE.ASCII, which builds the 52-letter array again for every word
  (16 s of the 22), and SE copying the growing list each round (time
  grows with the square of the length).
- *tools/emu_profile.sh fixed* (Tim: so we know what to optimise): it
  didn't copy LOGOLIB, so any program using the library stopped at
  once and B minus A came out near zero; trace_profile.py read banks
  10-19 as bank 1; per-line results took objdump -l's line info, which
  mixes up the banks (all at $A000): now from llvm-dwarfdump, each
  line-table sequence matched to its bank by function name and address.
  Checked: REVERSE 156 instructions a cell (node_new 70, car/cdr 24
  each, words.c:142 14); a CASCADE round [?] ~4,500 (machine and
  sraw_get 10% each, sraw_set 7%, template_prepare 6%).
- *Did the broken profiler mislead anything?* No. The only profile
  that decided work (2026-12-09, parse caching) ran on banks 1-8 and
  no library, which the bugs didn't touch, and the fix was confirmed
  by timings. emu_bench timings never used the profiler.
- *Re-profiled* (instructions per round, before -> after the fixnum
  fast paths below): REPEAT [make "x :x + 1] 2,271 -> 2,048; FOR, same
  body 3,616 -> 2,768; WHILE [:i < n] [make "i :i + 1] 3,628; a fib
  call (fib 10) 4,666. Spread everywhere: machine() 17-37%, stack
  access (sraw_*, stack_pargs) 20-25%, heap field reads (hraw_*,
  node_*) 15-25%; eval.c:0 (register saves and spills in machine) is
  13-17% on its own. FOR spent ~900 on general numbers (num_of,
  num_cmp, memset of num structs) for small whole numbers; REPEAT ~260.
- *Fast paths:* FOR's test and step (loops.c) and REPEAT's counter
  (eval.c repeat_next) use fixnums directly; REPEAT's general case moved
  to bank 19 (core/evalslow.c, BANK_EVALSLOW) since in machine() it
  cost 273 resident bytes: C stack room 1,560 -> 1,600 (-g build).
  tests/loops.lg: both sides of 16383, negative steps, 0.5 steps.
- *Evaluator step 1, stack mapping cache* (raw_x16.s SMAP): the bank
  and page for the last index high byte are kept in zero page
  (smap_hi/bank/page, stack.c), so an access in the same 256 entries
  takes 7 instructions instead of 14. Per round: REPEAT 2,048 -> 1,980,
  FOR 2,768 -> 2,678, WHILE 3,628 -> 3,321, a fib call 4,666 -> 4,555
  (2-8%, less than hoped: the rest of sraw_* is the call itself and the
  C side). 18 resident bytes. The same for the heap (HMAP) would need a
  128-byte table in always-mapped RAM; golden RAM has 111 free.
- *Step 3 (register saving in machine) dropped:* "eval.c:0" in the
  per-line profile is code without line info, not spills. Per address
  (emu_profile.sh ADDRS=path, new), a fib call runs 1,586 instructions
  in machine: 1.6% soft-stack (real spills), 28% moves between __rc
  registers (mostly arguments and results of the accessor calls), 20%
  branches, 10% compares, 5.5% jsr. Zero-page locals would not remove
  the argument moves. The rest of a call (~2,000) is in the accessors
  (hraw_*, sraw_*, stack_pargs): fewer accessor calls per Logo call is
  the lever (step 2), or the evaluator in assembly with them inlined.
- *Step 2 estimated, then two cheap parts done.* Per address, a fib
  call makes ~100 accessor calls, a WHILE round ~70; merging reads of
  the same node (call trees: tag, extra, a; variables: tag, a) and
  runs of pushes would save ~6-7%, so step 2 as a whole was left for
  the assembly evaluator, which would replace the same code. Done:
  - `stack_field(i)` (raw_x16.s): entry sp-1-i with the caller's bank
    restored, in one routine; loops.c, hof.c, cond.c, cascade.c read
    their frame fields with it (writes stay sset: about one a round).
  - `stack_pushv(n)`: user_call's six fixed frame entries go through
    pushbuf (golden RAM $0494, memmap.h) and are stored with one
    mapping, entry by entry only when the run crosses 256 entries. A
    first version mapping each entry saved nothing.
  - Per round, same session, ROM time left out: FOR 2,672 -> 2,469
    (-7.6%), WHILE 3,252 -> 3,156 (-3%), fib call 4,354 -> 4,229
    (-2.9%), REPEAT unchanged. Cost 172 resident bytes (C stack room
    1,585 -> 1,413; the deepest test uses 880).
  - Profiles vary by ~100-200 instructions a round in ROM (KERNAL
    interrupt time): compare without the ROM line.
- *Back to the list: arrays audited* (tests/arrays.lg: every primitive
  taking an array, origins 0 and 5, as UCBLogo) and *missing UCBLogo
  commands* listed in three groups (small, bigger, not for the X16);
  Tim: group 1 first.
- *Primitive table split* (resident RAM ran out: libindex.lg's C stack
  use left 252 bytes spare, under the 256 the emulator test wants):
  prims[] (resident) keeps fn, dflt, ctl and bank, 4 bytes; the name
  offset and min/max are prim_infos[] (names.c) with the names, both
  moved from bank 14 to bank 19 (BANK_NAMES). C stack room 1,303 ->
  2,652. procref_arity maps bank 19 for min/max (the parser's use);
  calls don't read prim_infos.
- *Group 1, first part:* BITAND BITOR BITXOR BITNOT ASHIFT LSHIFT
  RERANDOM (bits.c, bank 7: bank 2 was full), ERF (maths.c), GC ARITY
  (misc.c), TIMEIT (library: times a list as one REPEAT's body; Tim
  asked for a way to time two ideas). tests/bits.lg; UCBLOGO.md.
  Plan for the rest: library procedures where possible (no resident
  cost); C for pen modes, background, palette, CASE/COND, ERASEFILE,
  PARSE, RUNPARSE, READRAWLINE.
- *Group 1, pen modes and colours:* PENPAINT PENERASE PENREVERSE
  PENMODE (graphics.c; turtle.c pmode per turtle), SETBACKGROUND
  BACKGROUND SETPALETTE PALETTE (colors.c, bank 7), and in the library
  PPT PE PX SETBG BG PEN SETPEN. The background is palette entry 0:
  SETBACKGROUND copies its colour there, so CLEARSCREEN needs no
  change, and PENERASE draws colour 0. PENREVERSE XORs (gfx_xor;
  lo-res xor_line in bank 19, hi-res in hires.c); a moving turtle's
  trail skips each segment's first pixel (GFX_XOR_TAIL) or the joints
  would be XORed twice and vanish. tests/penmode.lg. C stack room
  2,652 -> 2,507.
- *WAIT gating in test builds fixed* (towards.lg and motion.lg had
  become flaky): mt_inwait is now on for the whole WAIT, not only
  inside each frame's hal_wait_ticks, and off while a WHEN handler
  started inside WAIT runs (when.lg otherwise counts 86, not 85).
- *Release build was broken since b561264* (bits.c in bank 7): the
  release LOGO.PRG also puts the line editor in bank 7 (console.c
  LINE_EDIT), which the test build leaves out, so bank 7 overflowed by
  402 bytes, then 1,446 with colors.c, and only `make` showed it. bits.c
  and colors.c moved to bank 14; `make emu-logo-test` now builds the
  release LOGO.PRG first.
- *CASE and COND* (cond.c, bank 18): CTRLK on CTL_RUN, bank byte 1/2;
  case_cond picks the clause (CASE: MEMBERP through prim_call, with a
  table entry on the C stack) or builds nested IFELSEs (COND), and the
  evaluator RUNs it. tests/casecond.lg.
- *PARSE RUNPARSE READRAWLINE ERASEFILE/ERF* (tests/parse.lg). ERF had
  been added as an error function by mistake: in UCBLogo it is
  ERASEFILE's short name; taken out. PARSE and RUNPARSE run in bank 1
  (the reader) behind resident p_parse/p_runparse in far.c: bank 1 in
  prims[] means bank 17 (BANK_PRIM_17). hal_fdelete: "S:name" on the
  command channel (dir.c, bank 18). READWORD now handles backslashes;
  READRAWLINE is the old raw READWORD.
- *Group 1 finished:* library FILEP NAMELIST PLLIST PON POPL BURYALL
  UNBURYALL BURYNAME UNBURYNAME GLOBAL ARC; VBARREDP (and VBARRED?,
  BACKSLASHEDP, BACKSLASHED?: library names can't hold "?", so they are
  table entries) and RAWASCII as primitives; BURY/UNBURY take contents
  lists. tests/libgroup1.lg. Next: group 2 (Tim to choose).
- *Group 2, debugging* (Tim: "debugging first"): TRACE UNTRACE STEP
  UNSTEP TRACEDP STEPPEDP (prims/trace.c, bank 13), TRACED STEPPED
  (library), PAUSE CONTINUE/CO (CTL_PAUSE, the last control code;
  core/pause.c, bank 17). Reports in core/debug.c (bank 19), one far
  entry dbg_hook; the evaluator calls it only while dbg_on (set by
  TRACE/STEP), at a call (after start_seq: report and STEP's first
  line), each body line (K_SEQ_*), each return, and before a tail call
  (a traced procedure gets its own frame). PAUSE pushes [prev pause_at]
  [proc][rp][K_PAUSE] and a K_DONE, so the machine returns to the REPL,
  which runs lines above it (never a nested machine call); at each
  prompt pause_at = sp ? sp - 1 : 0. Errors in a pause unwind to its
  frame (eval_reset); find_catch stops at pause_at. The parser lets
  CONTINUE/CO (P_CONTINUE, P_CO) end a line without their input.
  Resident cost 289 bytes (C stack room 2,355 -> 2,066 in the test
  build): the main loop +184, wrappers, 11 table entries. .bank7.data
  added to logo.ld (the pause prompt's buffer). tests/debug.lg.
  Found on the way: print_obj's output function must be resident (a
  bank-19 put crashed it on the X16 only); "You don't say" in a
  procedure now shows the line (dont_say puts the K_SEQ_STMT back), and
  .IMPLIEDSHOW works at a PAUSE prompt. emu_logo_test.sh: EMU_TAIL=n
  shows more of a failed run's log.
- *ERRACT* (Tim: "do 1 and 2 first": ERRACT, then the small ones,
  LOGOVERSION REDEFP CASEIGNOREDP PRINTDEPTHLIMIT PRINTWIDTHLIMIT
  FULLPRINTP DRIBBLE PREFIX FULLTEXT SAVEL): repl.c, after an uncaught
  error's message, runs the list with the stack as the error left it,
  under [prev pause_at][K_ERRACT]; when the REPL finds K_ERRACT on top
  again it finishes the error (eval_reset). So [pause] pauses in the
  procedure that went wrong. tests/erract.lg. It overflowed bank 7 in
  the release build (the line editor is there only in release), so
  **code bank 20** (BANK_LINEEDIT) now holds the line editor (x16/
  console.c, resident con_readline wrapper): stack and heap up one bank,
  heap ends at bank 60, minimum RAM 296 KB, gc-stress LOGO_BANKS 39.
  Not after "Out of space": looking ERRACT up may need a node, and
  tests/alloc.lg looped forever on the host when it did.
- *Small ones:* LOGOVERSION (0.3) and CASEIGNOREDP set and buried at
  start-up (repl.c special_var). CASEIGNOREDP "false: logic.c
  case_fold, looked up only when case could matter (EQUALP when the
  words differ only in case; MEMBERP of a word, SUBSTRINGP, BEFOREP).
  PRINTDEPTHLIMIT PRINTWIDTHLIMIT FULLPRINTP in print.c (PR_LIMITS
  from PRINT/TYPE/SHOW; list frames now 3 entries with a member count);
  PO/SAVE values get bars (PR_FULL), which they lacked. REDEFP in
  prims/redef.c's fixed_primitive. DRIBBLE NODRIBBLE: resident
  con_dribble, copied in con_redirected and repl.c get_line. PREFIX
  SETPREFIX: repl.c prefix_apply, from table.c file_name_arg. FULLTEXT
  and ARITY in prims/procinfo.c. SAVEL in the library. tests/settings.lg.
- *Bank 20 is now BANK_EXTRA* (6 KB taken of 8): the printer (from bank
  6, which overflowed by 350), FULLTEXT and ARITY (bank 10 overflowed,
  bank 3 needed room for CASEIGNOREDP), the redefinable check (bank 12
  overflowed by 70). Primitives there need resident wrappers (far.c:
  p_fulltext, p_arity), since the table's 4-bit bank field can't name
  it. Resident cost of this item: ~150 bytes (C stack room 2,066 ->
  1,915 test build, 2,319 -> 2,172 release); a memmove in prefix_apply
  had pulled libc's memmove (149 bytes) into resident RAM.
- *Found by the suites:* (1) special_var didn't protect the new word
  while word_bind allocated: gc-stress failed 77 tests ("write of freed
  node"). (2) DEFINE of a new name said "x is a primitive" on the X16
  only: in redef.c, `bind == NIL || !IS_FIX(node_b(bind)) || ...`
  compiled to a branch on flags left by an unrelated `ldy` (looks like
  an llvm-mos code generation bug: the NIL test never looked at the
  argument). Rewritten as `p = bind == NIL ? NIL : node_b(bind)`, which
  compiles correctly. Worth a minimal reproduction for llvm-mos.
- *Next (Tim's order):* macros, TAG/GOTO and SCRUNCH (done 2026-12-19);
  file positions last. Tim: other things first, before more language
  extensions.
- *Unexplained, once:* one 2 MB `make emu-logo-test` run had a test end
  with no @@END@@ (log ending at BASIC's READY.); three runs since, all
  71 pass. Watch for it.
- *tests/mouse.lg depends on the host pointer:* x16emu passes real
  mouse movement in while its window is under the pointer, and the test
  then sees [159 -119] or [127 -119] instead of [-1 1]. Three failures
  in a row today, then passes with the same build. Keep the pointer off
  the emulator windows during `make emu-logo-test`.
- emu_profile.sh warns when LOGO.elf has no debug info (make doesn't
  rebuild on a flag change: use make -B).
- *GC stress* (`make gc-stress`) found: a number as a stream name
  (`close -1`, from the file-name change earlier today) became a number
  again and was read as a node: streams.c as_name now interns it. Its
  LOGO_BANKS=36 meant a 10-bank heap before banks 18 and 19 took two:
  now 38; tests/gc.lg's NODES check fits that heap.
- Still to look at: the evaluator's cost per primitive call (~0.5 ms:
  MAKE.ASCII's WHILE body), FOR's fast path, WHILE.

**Done 2026-12-18: .IMPLIEDSHOW, editor keys, PICK on arrays** (Tim).
`.IMPLIEDSHOW "true` shows each value a typed line leaves over (misc.c
through far.c dont_say; 41 resident bytes). Editor keys in number order
(F3 cut, F4 copy, F5 paste, F6 find, F7 format, F8 load), confirmed.
PICK uses FIRST of an array, its origin.

**Done 2026-12-18: error compatibility sweep** (Tim). Every primitive we
share with UCBLogo (227) called with bad inputs of each kind, too few
and too many inputs (1,332 cases), and ~150 common mistakes, each run
alone in both (scratch scripts, not kept; tests/errcompat.lg keeps the
fixes). 133 cases differed; 109 now, all floats, deliberate departures
or the open questions below (UCBLOGO.md, "Sweep"). Fixed: || for the
empty word in every message; operators named as written in "not enough
inputs to +"; FPUT/LPUT onto words; (RANDOM start end); SENTENCE and
arrays; NAMEP of a list; PROCEDUREP/BURIEDP of a number; APPLY's
template checked first, a number as a template "I don't know how to
5"; SETPOS and SETVELOCITY name the whole list. No resident cost; bank
9 74 bytes freer.
*Then, all four (Tim: "do 1, 2, 3, 4"), 2026-12-18:* unknown
procedures reported when reached; list conditions in IF IFELSE TEST AND
OR NOT (prims/cond.c, bank 18; AND/NOT loops 7% slower: a bank switch);
file names and messages; extra inputs before ")". Details in UCBLOGO.md.
Directory listings moved to bank 18 (bank 1 overflowed in the test
build). C stack room 1,810 bytes.

**Done 2026-12-18: the Step 9 audit** (Tim: before the city builder).
- *Failure checks:* tests/fail9.lg (kept this time): ~170 bad calls of
  every Step 9 command (WHEN's conditions and limits, errors, STOP,
  THROW and OUTPUT in handlers; TIMER, WAIT, SETSPEED, SETVELOCITY,
  SETTRAIL, SPEED, VELOCITY; DEFTILE, SETTILE, TILE, CLEARTILES;
  PREPARSE; SORT and its tests; MAP MAP.SE FILTER FIND REDUCE FOREACH;
  RUNRESULT; THROW "ERROR). Host and X16 agree line for line; each
  error names the right input; the state afterwards is as left.
  Compared with UCBLogo where it has the command: the same, or clearer
  where UCBLogo names its library's helpers (UCBLOGO.md).
- *STOP (host SIGINT)* inside SORT's test, MAP, MAP.SE, FILTER, FIND,
  REDUCE, FOREACH, RUNRESULT, a running handler, a PREPARSEd procedure,
  TOWARDS in a loop: "Stopping...", told turtles back, the next line
  runs.
- *Fixed:* OUTPUT or STOP inside RUNRESULT is now UCBLogo's error 38
  "Can't use OUTPUT or STOP inside RUNRESULT" (OUTPUT used to leave the
  procedure around it); checked in unwind.c's catch_wanted (banked).
  STOP at an empty prompt clears handlers and moving turtles in repl.c,
  shared, rather than in the X16's line editor only (the host didn't;
  tests/stopline.lg now checks it). Stale comments in when.c (handler
  order, where STOP is handled); UCBLOGO.md's WHEN section (the STOP
  key removes handlers) and a new RUNRESULT/SORT/HOF section.
- *Resident room:* string literals in banked code are placed in
  resident RAM unless wrapped in BSTR: hof.c's " didn't output to "
  (Step 9), motion.c's "lines" "dots", and older ones in unwind.c,
  control.c, template.c, loops.c, repl.c now are. C stack room 1,715 ->
  1,779 bytes (release build). Bank 9 has only 24 bytes left.
- *Noted, not changed:* a handler that ends with OUTPUT drops the value
  silently (a value left as an instruction is still reported); WAIT
  takes any whole number of frames (WAIT 65536 is 18 minutes); SETPOS
  and SETVELOCITY name the bad member, UCBLogo's SETPOS the whole list
  (for the error-compatibility sweep). Once, at 512 KB, tests/textwin.lg
  never reached its end marker in the emulator; it passed alone and in
  a second full run: watch for it.

**Done 2026-12-18: docs tidied** (Tim). docs/usage-notes.txt and
docs/Unwritten-next.txt removed: every item in them was done (CURSOR,
SETCURSOR, BURIED; BEFOREP; SORT; Ctrl+C at the `~` prompt) or answered
(TOWARDS and DISTANCE; orbits before duel 2). The editor checks and the
turtle's colours confirmed by Tim. Still open: the city builder
(discussion; dropped 2026-12-31, Tim still planning it), the checks on
real hardware, and the backlog below.

**Done 2026-12-18: SORT's words faster; SORT really stable** (Tim:
do 1-3 of the ways to speed up words, then measure).
- Each member's rank (number, word, list, array) worked out once, into
  its cell's extra byte (cleared at the end), not at every comparison:
  for a word that meant copying its text to see if it was a number.
- Words compared through their canonical (lower-case) forms where
  they're stored, 4 characters to a node, stopping at the first
  difference; the same canonical word (same word, or differing only in
  case) is equal at once.
- Bug fixed: SORT wasn't stable when a pass had an odd number of runs
  (the leftover, latest, run merged in front of earlier ones: sort
  [abcd Abcd ABCD abcD] put abcd last). A marker cell in the queue ends
  each pass; a leftover run goes to the back unmerged.
- X16, ms (was): 200 two-letter words 517 (1533), 200 words sharing a
  6-letter prefix 583 (2633), 200 numbers 467 (450). tests/sort.lg:
  word cases and stability. Bank 18: 4.4 KB used. No resident change.

**Done 2026-12-18: MAP MAP.SE FILTER FIND REDUCE in C** (Tim: 2x is a
good improvement; keep the Logo versions as examples).
- prims/hof.c (bank 18): FOREACH's variants (prims.def CTRLK, the
  table's bank byte = variant), so they share its data lists, words as
  characters, # and ?REST. Loop frames grew to 12 entries (f8: what's
  collected). lib/LOGOLIB's MAP MAP.SE FILTER FIND REDUCE LIB.COLLECT
  LIB.WORD removed; tests/library.lg's output unchanged (BURIEDP now
  asked of CROSSMAP, still in the library). The index's rule now also
  depends on the folder, so removing a file rebuilds it.
- X16, 200 items, ms (was in Logo): MAP 383 (750), FILTER 400 (700),
  FIND 383 (600), REDUCE "SUM 300 (617), MAP.SE 533 (2783); FOREACH
  alone 350 is the floor (running the template).
- examples/hof.lg: MYMAP MYMAP.SE MYFILTER MYFIND MYREDUCE, recursions
  with the Haskell definitions beside them; same output in UCBLogo.
- Resident RAM: C stack 1715 bytes (1785 before: five table entries and
  the hof wrapper). Bank 18: 3.8 KB used of 8.

**Done 2026-12-18: SORT in C** (Tim: start with SORT; keep the Logo
versions as learning examples, as Haskell books do).
- `SORT list` / `(SORT list test)`, prims/sort.c: an X16 Logo addition
  (UCBLogo has none). Bottom-up merge sort on a private copy, relinked
  in place; stable. Default order as examples/sort.lg's ORDER, in C
  (lists nested > 12 deep are an error: the 6502 stack). A control
  primitive (CTRLV of CTL_WHILE) run as a loop frame (loops.c PH_SORT),
  so a test template runs between merge steps; tests/sort.lg.
- *Code bank 18* (BANK_SORT), for SORT and the C MAP/FILTER/... to come:
  the stack moves to banks 19-26, the heap to 27-58, still inside a
  512 KB X16's 64 banks (no fewer nodes). x16/dir.c moved from bank 8 to
  bank 1 to make room for the loop hooks in bank 8.
- examples/sort.lg is now `MERGESORT` (a primitive's name can't be a
  procedure's), the learning copy.
- X16 times, ms: 200 numbers 450 (MERGESORT 14167), 200 words 1533,
  1000 numbers 2850, with "LESSP 1217, with [[a b] :a < :b] 2067. Words
  are slow from copying both words' text per comparison: a target.
- Resident RAM: C stack 1785 bytes (was 1822: the table entry and the
  sort_step wrapper).
- Next (agreed order): MAP, MAP.SE, FILTER, FIND, REDUCE as primitives
  in bank 18, the Logo versions kept as examples.

**Done 2026-12-17: playtesting fixes (Tim's report).**
- *WHEN handlers take turns* (when.c `when_take`: round robin from the
  last one run). Lowest-numbered-first let a handler that is always due
  starve the rest: orbits' TICK takes ~13 frames but ran every 10, so
  `[key]` never ran (no controls, no Q); duel's takes 4.1 of 4.
- *STOP clears handlers* (Tim's decision): Ctrl+C, in a program or at
  the prompt, removes every WHEN handler and stops self-moving turtles
  where they are (`when_poll(WHEN_STOP)`). An error in a handler still
  leaves them (the live-system rule). Before, DUEL's `[every 4]` kept
  firing at the prompt, so Ctrl+C looked stuck.
- *TEXTSCREEN* clears the rows above the strip: tile glyphs on the text
  layer showed as white characters (the "strange screen" after a game).
- *THROW "ERROR* shows the caller's line (UCBLogo); RUNRESULT added.
- *Games:* Q quits all of them; at the end a key press tidies up
  (CLEARTILES CS TS). Noughts ~1.5 s a move (was 6-8 s: lines read as
  words, forks counted on the lines through the square). Duel and
  duel2 play in FULLSCREEN; duel2's batteries are tile bars. Orbits
  ticks every 15 frames. Rift's jump no longer draws a line. Duel and
  orbits clear leftover tiles at the start. The games share procedure
  names (TICK, KEY.PRESSED...), so each file sets `"game` when loaded
  and its main procedure refuses to run if another game was loaded
  since (orbits' TICK had run inside DUEL: blue planet, orbit lines).
- *Resident RAM:* screen_set moved to bank 15 behind a wrapper and
  con_resize with it; C stack 1,822 bytes (was 1,589). Bank 8 has ~30
  bytes, bank 15 ~160: new code goes elsewhere.
- *Mouse in the emulator:* `make run RUN_FLAGS=-capture` (README).

**Proposals, 2026-12-16** (TOWARDS and duel 2 answered and built
2026-12-17; the city builder was dropped 2026-12-31: Tim is still
planning it).

*TOWARDS.* UCBLogo's `TOWARDS [x y]` outputs the heading from the
turtle to a point (probed: `towards [10 10]` from home is 45; towards
its own position is 0; `towards "a` is "towards doesn't like a as
input"). Small and standard. Proposed extensions for games:
1. `TOWARDS n`: a turtle number (`SETH TOWARDS 2`); a number can't be
   mistaken for an [x y] list. MicroWorlds-style Logos take turtle
   names here.
2. `DISTANCE [x y]` and `DISTANCE n`: not in UCBLogo, in LCSI's Logos;
   games need it constantly (examples/check/duel.lg computes it by hand).
3. With several turtles told, both answer for the first (as POS does).
4. Aiming ahead of a moving target (lead / intercept) as a library
   procedure, `LEAD`, rather than a primitive.
Recommendation: TOWARDS with the extension, plus DISTANCE; LEAD in the
library. Question for Tim: standard only, or with turtle numbers and
DISTANCE?

*Duel 2: a special weapon or defence per ship* (Tim: "like Star
Control"; an original roster, each with the torpedo plus one special,
paid for from a recharging battery; players pick ships first):
- Seeker: homing missile, re-aimed each tick (TOWARDS, SETSPEED).
- Warden: shield bubble, hits ignored for 1.5 s (PUTSH shape, a flag).
- Mason: lays mines that drift in orbit, explode on contact (extra
  turtles, WHEN [touching]).
- Phantom: cloak, invisible and trail-free for 3 s (HT, PU, TIMER).
- Gale: a pulse that shoves the enemy away, gravity reversed
  (DISTANCE, the duel's gravity with the sign flipped).
- Lancer: blinks a short way forward (SETPOS, a flash of dots).
Limits: 32 turtles (2 mines per Mason); 16 handlers (use [touching n]
per ship and work out the attacker in the handler); per-tick work tiny
(the missile re-aims a few times a second).
Proposed: keep examples/duel.lg as the simple teaching example, and
make "duel 2" the advanced version (ship choice, specials, later exact
orbits from the orbits showcase): simple duel -> orbits showcase ->
duel 2. Questions for Tim: (1) TOWARDS as above? (2) these six ships,
or his own designs? (3) duel 2 as a separate advanced example? (4)
duel 2 before or after the orbits showcase?

*Answers, 2026-12-17 (Tim; a longer reply was lost):* duel 2 is a
SHOWCASE (not a teaching example). Its six ships' specials, as Tim
set them (replacing the proposal above where they differ):
1. Seeking missile.
2. Temporary shield.
3. Active mines that slowly chase the target, and can also hit the
   ship that laid them.
4. Cloak, until the ship fires.
5. Gravity push.
6. Random hyperspace jump.
Then (2026-12-17): TOWARDS as UCBLogo plus turtle numbers (TOWARDS 2),
and DISTANCE too: built the same day. The orbits showcase comes before duel 2.

(A city builder was proposed the same day; Tim dropped it as an option
on 2026-12-31, as Tim is still planning it. It may come back as a
proposal of its own.)

**Done 2026-12-16: Step 9d, WHEN handlers** (PLAN.md 9d). As built,
with two changes from the design below: WAIT is a machine loop
(K_WAIT), not a primitive that runs handlers itself (nesting machine()
corrupts its static locals on llvm-mos); and the motion task moved
into RAM bank 5, after the images, to give back low RAM. Found on the
way: motion.c cleared the table from a constant in its own code bank,
which reads as bank 5's bytes once bank 5 is mapped (garbage turtles
moving); mt_xfer's buffers must be resident. Design as planned:
- *Where turtles are, for the interrupt.* TOUCHING needs every visible
  turtle's pixel, moving or not. A second region of bank 5, after the
  motion table: per turtle SP_XL/XH/YL/YH and SP_VIS (32-byte arrays at
  $A600). The engine writes it whenever it places a sprite
  (place_sprite, turtle_show; resident helper), the motion task as it
  moves one. Cleared at start-up after spr_load_images.
- *Handler table* (16 entries, bank 5 at $A700, byte arrays): kind, a,
  b, n (16-bit), counter, state (true last frame), fire (set by the
  checker, cleared by C). Instruction lists and condition lists are Logo
  objects in a resident array (GC roots).
- *Who checks what.* The interrupt (motion.s, after moving): touching
  (16x16 boxes on SP_*), edge (MF_STOPPED newly set), every n, click (a
  press counter the mouse task bumps). The Logo side, once per new
  frame: key (con_keyp), over (gfx_read at the turtle's pixel; mode-
  independent; may miss a frame during a long primitive or a
  collection). Edge-triggered: fire when true now and not last frame.
- *Running.* ev_any (golden RAM) is checked with mt_any between
  instructions (eval.c), each frame of WAIT and at the prompt. The
  lowest-numbered fired handler runs as an inserted call (a frame like
  a template's, so STOP ends it and errors say "in WHEN [cond]"); a
  K_WHEN marker clears "in a handler" when it returns; one at a time.
- *At the prompt:* con_readline returns early (CON_EVENT) when ev_any is
  set, keeping the typed text; the REPL runs the handler(s), then the
  line editor redraws the prompt and the unfinished line.
- *TIMER*: the KERNAL's jiffy clock (RDTIM) minus a reset value, in
  seconds; host: ticks counted in WAIT.
- Code: probably code bank 17 (bank 16 has ~425 bytes).

**Done 2026-12-09 (option B chosen):** the parser, reader and printer
are no longer recursive; pending work sits on the evaluator stack. The
printer moved to bank 6 (C stack room 1,199 → 1,749 bytes). The emulator
tests fail if a test uses more than 200 bytes of 6502 stack or leaves
under 256 bytes of C stack. Bank 6 is nearly full (7.7 of 8 KB): new
code goes in bank 8.

**Done 2026-12-09:** loop primitives `FOR FOREACH WHILE UNTIL DO.WHILE
DO.UNTIL` in C (`src/prims/loops.c`, code bank 8 with the templates),
matching UCBLogo 6.2.5 (`tests/loops.lg`; remaining differences are
error wording only, where UCBLogo's messages come from its Logo library).
`FOR` reads `[var start end step]` as UCBLogo does: each member run on
its own, step only with exactly four members. Instruction lists are
parsed when first run. Numbers to/from text (`numtext.c`, 3 KB) moved
from low RAM to bank 7: C stack room 1,175 → 4,511 bytes.
Benchmarks (1000 rounds of `make "s :s + :i`): `REPEAT` 0.91 s, `FOR`
1.76 s, `WHILE` 2.39 s; `FOREACH` over 500 items 1.73 s.

**Done 2026-12-09: 5d-2 library loading.** "I don't know how to X" loads
`LOGOLIB/X.LG` (UCBLogo's autoload) from the parser, `( )` calls and
`APPLY`/`FOREACH` templates; library files may only define procedures
(so loading never runs Logo code mid-parse), everything loaded is
buried (`WF_BURIED`; `BURY UNBURY BURIEDP`), and a file with an error is
closed and reported. HAL: `hal_file_open/readline/close` (X16: KERNAL,
logical file 4, missing file detected from the drive status channel).
Library sources in `lib/LOGOLIB/`, copied next to LOGO.PRG by the build;
test fixtures in `tests/LOGOLIB/`. *Decision:* no start-up core file —
with autoload it isn't needed (and costs start-up time and memory);
easy to add later (`LOAD` in Step 7).

**Done 2026-12-09: 5d-3 the library.** `lib/LOGOLIB/`: `MAP MAP.SE FILTER
FIND REDUCE CROSSMAP CASCADE CASCADE.2 TRANSFER REMOVE REMDUP COMBINE
PICK ISEQ RSEQ PUSH POP QUEUE DEQUEUE` (helpers `LIB.COLLECT LIB.WORD`),
written from the UCBLogo manual's descriptions (not its GPL source),
built on the C `FOREACH`. `tests/library.lg` is identical to UCBLogo.
Needed for it, also done: `TO` with optional `[:x default]`, rest `[:x]`
and default-count inputs (`tests/inputs.lg`, UCBLogo's syntax; PF_VAR
procedures, defaults precompiled as MAKE trees, set-up in bank 8);
`~` line continuation; `?REST`/`?IN`/`?OUT` (any `?word` that isn't a
procedure is a variable; FOREACH binds `?REST`); `LOCALMAKE NAME IGNORE`
primitives. Speed: `MAP` over 500 items 3.05 s (~6 ms per item; a C
`MAP` would be ~2x faster — backlog).
Fixed: the 5d-2 autoloader wrote the RAM-bank register from banked
code in its error path (harmless, same bank, but against the rule); the
bank check had flagged it and the output filter hid it.

**CSLS programs, 2026-12-09** (Harvey, *Computer Science Logo Style*,
from `~/opt/src/ucblogo/csls`, run in both interpreters, not copied in):
- All files load like UCBLogo except `pascal`, `plot`, `streams` (need
  `.MACRO` / backquote) and `master`, `mines`, `buttons` (UCBLogo-only
  helpers `CSLSLOAD`, `LogoPlatform`).
- Output identical to UCBLogo: `pour [8 5 3] 4` (water-jug search),
  `pokerhand`, the `match` pattern matcher; `student` matches for its
  first 10 lines, then needs `THROW`.
- Fixed to get there (`tests/compat.lg`, identical to UCBLogo): an
  instruction may span any number of lines (the reader now resumes line
  by line; "Line too long" is gone), an open `(` continues a line,
  `|...|` quoting, `MEMBERP` on arrays, and programs may redefine the 20
  primitives that are library procedures (or absent) in UCBLogo
  (`QUOTED REVERSE ABS FOR ...`).
- **Missing, by how many CSLS programs use it:** `CATCH THROW ERROR` (9),
  `FOREVER` (9), `TEXT DEFINE PROCEDUREP NAMES ERASE ERPLS COPYDEF`
  (Step 7), `TEST IFTRUE IFFALSE` (5), `READCHAR READWORD READLIST KEYP`
  (5), `CLEARTEXT SETCURSOR CURSOR` (4), `LABEL FILL ARC SETPENSIZE
  PENPAINT PENERASE SETBG` (Step 8), `OPENREAD SETREAD CLOSE OPENWRITE
  SETWRITE EOFP` (Step 7), `SIN COS EXP LN FORM`, `TIME`, `TONE` (Step 6),
  `.MACRO` and backquote, `GOTO`, `MOUSEPOS BUTTONP`.
- Code size: bank 1 7.8 KB and bank 3 7.8 KB (about 400 bytes free
  each); new primitives go to banks 2, 6, 7 or 8.

**Hutton's tic-tac-toe, 2026-12-09** (`examples/tictactoe.lg`, from
*Programming in Haskell* ch. 11, written independently): output
identical to UCBLogo, including play. Needed `READLIST READWORD` (added)
and parentheses inside lists kept as characters until the list is run
(UCBLogo: `[Your square (1-9)?]` prints as written; runparse now splits
`(`, `)`, also off quoted words). **Speed is the problem:** about 0.5 s
per grid at real X16 speed (234 grids 122 s), so replying to the first
move (~55,000 grids) would take ~8 hours. Options in the reply to Tim.
Bank 1 is now 8,036 of 8,188 bytes.

**Hutton exercise version, 2026-12-09** (`examples/tictactoe-fast.lg`):
one board array changed in place, a base-3 position number, every
position's value remembered in a 19683-entry array (Hutton's "build the
tree once"), search stopped as soon as the mover finds a win (exact
values, so the memo stays valid), win check only through the square just
played. Same moves as the plain version in all 17,280 positions 2-5
moves deep (`tools/check_examples.sh build/host/logo full`); a scripted
game is identical to UCBLogo. X16 real speed: first reply 105 s (to a
corner, 673 positions) or 165 s (to the centre, 1001 positions); later
replies ~0.4 s (all positions already known). Arrays may now have up to
59049 members (length stored as a raw 16-bit number).

**Speed option 0 done, 2026-12-09:** loops re-parsed their instruction
lists every time the loop statement started. `FOR WHILE UNTIL DO.WHILE
DO.UNTIL` now take parsed lists from the evaluator's cache, and FOR's
start/end/step members that are numbers or `:variables` skip parsing.
The cache (eval.c `list_trees`) became two-way set-associative, 32
entries (208 bytes): the 16-entry direct-mapped one lost lists to
collisions (first tic-tac-toe reply: 4,288 parses before, 70 after).
Real X16: loops started repeatedly inside procedures 10.23 -> 5.82 s
(`bench/forinproc.lg`), tic-tac-toe first reply 105.5 -> 84.2 s; other
benchmarks unchanged. Profile (418,000 instructions per position before
the fix): heap access 23%, evaluator stack 16%, evaluator 15%, parsing
13-15% (now ~0), allocation 11%, arrays 8.5%.
Also: the profiler failed silently past 10M instructions (fixed); x16emu
runs use `-sound none` (CoreAudio failures stopped every test).

**Done 2026-12-09: `CATCH THROW ERROR`** (UCBLogo behaviour, see
UCBLOGO.md "CATCH, THROW, ERROR"; `tests/catch.lg`). CATCH and loop
frames are now chained on the evaluator stack (`xp`, eval.h: a CATCH
frame is 5 entries, a loop frame gained a link and is 11), so THROW and
errors unwind procedure frames and loops innermost first and put back
inputs, locals, FOR's variable and FOREACH's `#`/`?REST`. This also
fixed an old bug: an error inside a top-level FOR left the variable
changed. Errors carry UCBLogo's error codes (`err_code`); `err_simple`
takes one. A caught error resumes the evaluator from the REPL's
handler (`eval_catch_error`, `eval_resume`). The rare work (unwinding,
THROW, CATCH set-up) is in `src/core/unwind.c`, code bank 6; resident
cost ~1.0 KB (C stack room 3,493 -> 2,554 bytes; part of it is
`machine()` no longer inlined into `eval_line`, which costs nothing per
call). Speed unchanged (fib 3.59 s, tailloop 6.18, forinproc 5.88).
**Code banks 9 and 10 added, 2026-12-09** (Tim chose "the heap starts
later" over a smaller evaluator stack): stack now banks 11-18, heap
19-50, minimum RAM 216 KB (was 200); a 512 KB machine still gets the
full heap and 13 spare banks. `unwind.c` moved to bank 9
(BANK_CONTROL, for the rest of Step 5's control primitives); bank 10
(then reserved for sound; now BANK_MATHS, see below) Free then: bank 1 121, 2 2,160, 3 387,
4 1,749, 6 2,029, 7 1,138, 8 1,498, 9 6,328, 10 8,188 bytes.
Add further banks the same way (bank.h, memmap.h, logo.ld, Makefile).

**Done 2026-12-09: `FOREVER TEST IFTRUE IFT IFFALSE IFF`** (UCBLogo
behaviour, see UCBLOGO.md; `tests/forever.lg`). With no control codes
left (`ctl` is 4 bits, all 16 used), `FOREVER` is `REPEAT` with one
input (count -1) and `IFTRUE`/`IFFALSE` are `IF` with one input;
`TEST` (bank 9, `src/prims/control.c`) keeps its result in a hidden
variable made local to the calling procedure. Resident cost ~0.3 KB.

**Done 2026-12-09: `READCHAR RC READCHARS RCS KEYP KEY?`** (bank 7,
repl.c; `tests/readchar.lg` identical to UCBLogo). They read the input
stream a character at a time (HAL `con_getc`): the keyboard on the X16
(no echo, no Return needed; arrow keys arrive as their codes), the test
file in test builds, standard input on the host, where, as in UCBLogo,
the rest of a line is then read as instructions. `KEYP` peeks the
KERNAL keyboard queue (`cx16_k_kbdbuf_peek`); reading a file it is
false only at the end. Resident cost 128 bytes.

**Done 2026-12-09: the STOP key** stops a running program: every 256
instructions or REPEAT rounds the evaluator calls `hal_stop_key` (X16:
KERNAL STOP, `src/hal/x16/stop.s`, then the keyboard queue is emptied;
host: SIGINT). Error 16 `Stopping...` as in UCBLogo, but not caught by
`CATCH "ERROR` (deliberate, see UCBLOGO.md). Host tests send SIGINT
(`tools/run_tests.sh`).

**Done 2026-12-09: maths.** `SIN COS ARCTAN RADSIN RADCOS RADARCTAN EXP
LN LOG10`, fractional `POWER` (`src/prims/maths.c`, code bank 10 =
BANK_MATHS) and `FORM` (`src/prims/form.c`, bank 2). llvm-mos has no
maths library, so these are our own single-precision routines: reduce
to a small range, short series by one Horner loop over coefficient
tables, undo the reduction. Angles reduce by whole quarter turns, exact
in degrees (`SIN 180`, `COS 90` are 0). Measured against libm double
over 400,000 inputs each: worst relative error 1.5e-7 (SIN, COS), 2-3e-7
(ARCTAN, LN), 9e-8 (EXP); RADSIN/RADCOS 3e-9 absolute. `tests/maths.lg`
matches UCBLogo to 4 decimal places; deliberate difference: `LN 0`, `EXP
1000`, `POWER -8 1/3` are errors (UCBLogo outputs inf/nan). The host
build now uses `-ffp-contract=off` (no fused multiply-add) so its floats
round exactly as the X16's. Sizes: bank 10 6.0 KB, bank 2 7.3 KB; low
RAM -250 bytes (the float compare/divide library routines are resident):
C stack room 1,826 bytes. **Sound (Step 6) gets bank 11** (bank.h,
memmap.h, logo.ld, Makefile; minimum RAM 224 KB).

**Done 2026-12-10: 6a `TONE`, code bank 11.** `TONE pitch duration`
(`src/prims/sound.c`, bank 11 = BANK_SOUND) plays a square wave on PSG
voice 0 for duration 60ths and returns when it ends: UCBLogo's
undocumented TONE (its Mac version takes 60ths; CSLS `crypto` uses
`tone 440 15`), fractions dropped, nothing if either input is 0 or
less; pitches above 24,411 Hz (the 16-bit PSG limit) play at 24,411.
`WAIT` moved to bank 11; both now check the STOP key every tick
(`WAIT 60000` couldn't be stopped). Test builds keep a checksum of
every PSG register write (read back from VRAM on the X16) and print
`sound XXXXXXXX` after the run, like `screen`; `tests/sound.lg` agrees
on host and x16emu (2 MB, 512 KB, 224 KB). Stack now banks 12-19, heap
20-51, minimum RAM 224 KB. C stack room 1,795 bytes; bank 11 973 bytes.
*Heard by Tim 2026-12-10* (`make run`: `tone 440 60`): as described.

**Done 2026-12-10: 6b background sound queue.** Tim chose: `TONE`
stays blocking (UCBLogo); new `BGTONE pitch 60ths` queues (pitch 0 is a
rest; integer inputs, 0-24,411 Hz, 0-65,535 ticks), `QUIET` empties the
queue, `SOUNDP`/`SOUND?` is TRUE until the last note ends; the STOP key
also quiets it. Played on PSG voice 1 (TONE uses voice 0, so they mix)
by the 60 Hz VSYNC interrupt: `src/hal/x16/sndirq.s`, a 16-entry ring
(15 usable; a full queue makes BGTONE wait) in **golden RAM $0400-$045A**
(first use of it; memmap.h). Resident cost is only the interrupt stub
(maps bank 11 in, calls `bg_tick` there, puts the bank back) and the
remove routine; installed by the first BGTONE (`hal_init` runs before
the code banks are loaded). The handler saves VERA CTRL and port 0's
address. The X16 sound HAL is now mostly in bank 11
(`src/hal/x16/sndbank.c`); `err_stopped` and `snd_shutdown_x16` reach it
through FARV (both added to check_banks' ALLOWED). Host build simulates
the queue, advanced by `hal_wait_ticks`, so `tests/bgsound.lg` (timing
via SOUNDP, full queue, rests, QUIET, drawing while playing) gives the
same output on both. Checked by recording x16emu's audio (`-wav`,
without `-sound none`) and measuring it: notes, rest and lengths exact
to the tick, voice silenced at the end, also while the turtle draws.
C stack room 1,660 bytes (test build 1,462); bank 11 1,766 bytes.
*Heard by Tim 2026-12-10* (`bgtone 262 20 bgtone 330 20 bgtone 392
40 repeat 36 [fd 60 bk 60 rt 10]`): plays while the turtle draws.

**Done 2026-12-10: 6c FM `PLAY` and `INSTRUMENT`.** `PLAY notes` plays a
word, or a list of words joined with spaces, in X16 BASIC's FMPLAY
notation (`[t120 o4 l8 c d e f g2 r4 >c]`: tempo, octave, lengths, dots,
sharps/flats, rests, volume...) through the ROM's own player
(`bas_fmplaystring`) on FM channel 0, and returns when it ends (like
TONE; the player also stops on the STOP key, then we release the note
and report Stopping...). Letters go to capitals; up to 255 characters.
`INSTRUMENT n` loads ROM patch 0-162 (`ym_loadpatch`, as FMINST).
*Decision:* PLAN's `PLAY [C4 E4 G4]` would mean quarter notes in this
notation, not octave 4; we use the X16's documented language rather
than invent one. `src/hal/x16/fm.s` (bank 11) maps ROM bank 10 in via
$01 and saves llvm-mos's callee-saved rc20-rc29 ($0E-$17, inside the
KERNAL's r0-r15, which the ROM uses) in golden RAM $0460; the note
string is in golden RAM $0500 (the ROM wants low RAM). Host: inputs
checked, calls logged (LOGO_TRACE_SND); `tests/fm.lg`. Checked by WAV
(FFT): C4 E4 G4 quarter notes at 120 bpm 0.5 s each, rest, patch 64 at
A5 880 Hz, and an FM C3 sounding together with a BGTONE (the queue's
interrupt runs fine during the ROM player). Resident cost 32 bytes.

**Step 7 is complete (2026-12-11), with its audit:**
- **String literals out of low RAM:** banked files' string literals were
  resident (clang's section pragma moves only named constants). New
  `BSTR("...")` (bank.h) puts one in the file's bank; applied to the 37
  literals passed straight to err_str/err_simple/con_puts/puts_ (strings
  read at once, so the bank is mapped). C stack room 1,627 -> 2,053.
  Not used for strings handed to word_from_text/intern (they can switch
  banks while reading) or kept for later.
- Per-function comments in arith.c, data.c, logic.c, error.c (Tim's
  list for after Step 7).
- Benchmarks all within 2% of Step 5 (PLAN). Step 5's applycall 0.71 s
  was a recording slip: the Step 5 build measures 1.07 s.
- KERNAL interrupt and llvm-mos's callee-saved registers ($0E-$17, in
  the KERNAL's r6-r11): the KERNAL symbols show no save/restore around
  its interrupt code, but every test and benchmark runs with the 60 Hz
  interrupt and none has gone wrong. **Check again in Step 8** when
  mouse or joystick reading is turned on (the KERNAL's mouse code runs
  in the interrupt).
- Banks 1 (82 bytes free) and 7 (38) are full: new code goes to other
  banks.

**Done 2026-12-11: editor cut/copy/paste, whole lines** (Tim chose this
over a Shift selection for now; keys remapped 2026-12-18 to F3 cut,
F4 copy, F5 paste — the keys below are the old ones). F4 cuts
the cursor's line, F6 copies it and goes down a line, F8 pastes the
clipboard above the cursor's line; F4 or F6 again at once adds the next
line, so several lines move together (nano-style), any other key starts
a new clipboard. The clipboard is a 5th borrowed stack bank (8 KB;
edbuf.h ED_CLIP), emptied at each EDIT. Ctrl+X/C/V can't be used: on
the X16 Ctrl+C is STOP, Ctrl+V is F11's code, Ctrl+X Shift+Tab; and
Shift+arrows give the same codes as arrows (a selection would read the
KERNAL's modifier state). Bank 11 6.7 KB; C stack room 1,620 bytes.

**Done 2026-12-11: editor function keys and command-line history**
(Tim). Editor: **F2** saves and leaves; **F10, Esc, STOP** quit without
saving (Esc as DOS programs use it); F1 Help, F3 Find, F5 Load, F7
Format show "not implemented yet" on the status line until the next
key, other function keys "no use yet". *Later (Tim):* load, find,
help, and format (as a helper library). History: the REPL keeps the
last 20 lines typed at a prompt (`core/history.c`, heap T_STR chains,
not READLIST's or files'); Up/Down in the X16 line editor, and in the
test builds' and host's line readers (`hal/con.c con_recall`), so
`tests/history.lg` (raw key bytes) runs everywhere.
- **Found:** string literals in banked files go to *resident* .rodata
  (the section pragma only moves named constants): the editor's
  status texts cost 300 bytes of low RAM until made named arrays. Other
  banked files have many literals (error messages, "Make \"" ...): for
  the 7f audit.
- Status-line messages go after 3 seconds (Tim): `con_getc_wait`
  (hal.h) polls the keyboard a frame at a time; builds reading a file
  just read on, so only the keyboard check below can show the timeout.
- `con_history` reuses word.c's `str_copy` (lines up to 255
  characters come back). C stack room 1,666 bytes.

**Done 2026-12-11: 7d the editor** (Tim: Esc keeps, STOP cancels;
function keys later; memory option (a), refined: the text borrows the
top 4 evaluator-stack banks rather than heap banks, free unless EDIT runs
deep in a recursion). `tests/edit.lg` (generated by
`tools/make_edit_test.py`: raw key codes) covers editing, new
procedures, STOP, `(EDIT)`, a mistake sent back to the editor, long
lines, Tab, EDN/EDPL/EDNS/EDPLS/EDPS/EDALL.
- `src/services/editor.c` (bank 11): gap buffer, keys, drawing only what
  changed; `src/services/edbuf.c` (resident: switches banks to reach the
  text); `src/hal/x16/edscreen.c` (bank 11): an 80x60 map of its own at
  VRAM $14400, scale 1x, graphics and sprites hidden, all registers put
  back on leaving; host: an in-memory screen (`LOGO_EDSCREEN=1` prints
  it). `.EDIT` (repl.c) fills the text with PO's output
  (`con_output = CON_TO_EDITOR`), runs the editor, reads it back with
  LOAD's `read_file`; EDIT and friends are lib/LOGOLIB files.
- **Bugs found on the way:** `.EDIT`'s error handler left `src_lb`
  pointing into a dead stack frame (an error inside a TO body), which
  corrupted memory about one run in 20; the evaluator stack also needed
  restoring there. The test runner now sets AddressSanitizer's
  `detect_stack_use_after_return`. EDIT/ED needed a default input count
  of 1 (`to edit [:ed.what []] 1`), or `edit "sq` ran EDIT with none.
- **Low RAM:** the editor's resident parts cost ~400 bytes; plot and
  line drawing (gfx.c, ~600 bytes) moved to the turtle's bank 4. C stack
  room 1,741 bytes. Banks: 4 7.1 KB, 7 7.1 KB, 11 5.3 KB, 12 7.7 KB.
- *Needs Tim at the keyboard* (`make run`): `edit "anything`, type,
  arrows, PgUp/PgDn, Esc and STOP; then `fd 50` to see the picture
  survived.

**Done 2026-12-11: 7e friendly error messages** (`tests/errmsgs.lg`,
as UCBLogo apart from UCBLOGO.md "Error messages").
- Operators: the parser marks call trees written as operators
  (`TC_INFIX` in the node's extra byte, above the input count, now read
  through `TC_NARGS`); the evaluator copies the mark to `cur_infix` for
  the 11 operator primitives only, on the path that already tests for
  them, and clears it when APPLY/loops dispatch. error.c names `/`.
- The line: proc_cache marks each line's first tree (`TC_LINE`);
  `current_line_impl` (unwind.c) finds the running instruction from
  the procedure frame's [rem][K_SEQ] entry and counts marks. Shown by
  the REPL under the message, ERROR's fourth item. Errors while
  preparing a body (`parse_proc`/`parse_line`, parse.c) report that
  procedure and line.
- **Low RAM:** the message-building extras and the post-load start-up
  (eval_init, words_init, prims_init: `setup.c`) moved to bank 9 behind
  wrappers; C stack room 1,391 -> 1,744 bytes.

**2026-12-11: up to 6 files open** (was 4; Tim). The KERNAL allows 10
logical files and drive 8 has 13 data channels; how many CMDR-DOS on a
real SD card holds open at once is the open check below.

**Done 2026-12-11: 7c file streams** (`src/prims/streams.c`, bank 7;
`tests/streams.lg` matches UCBLogo apart from UCBLOGO.md "File
streams"). Open files are named in `stream_name[]` (indexed by HAL
handle, a GC root); `stream_reader` is SETREAD's file, `con_output`
SETWRITE's. READLIST/READWORD/READCHAR(S)/KEYP follow `stream_reader`
(READLIST by pointing the REPL's line reading at the file for the
call); prompts and error messages go to the screen, the writer is put
back after an error. HAL: `hal_fopen` takes a mode ('r' 'w' 'a';
X16 ",S,A" appends), `hal_fgetc` added.
**Low RAM:** the 12 new primitives' table entries cost ~270 bytes;
won back by sharing the reader's word buffer with runparse's
(`tbuf` = `wbuf`, reader.c: they never overlap). C stack room 1,390.

**Done 2026-12-11: 7b `SAVE` and `LOAD`.** SAVE (listing.c) sends
POALL into the file (`con_output`, below); the file matches UCBLogo's
byte for byte (`tests/saveload.lg`). LOAD is `lib/LOGOLIB/LOAD.LG`:
`run .load :load.file`, then STARTUP; `.LOAD` (repl.c) reads the file
with the library loader's code (`read_file`): TO defines (keeping the
source, silently), other instructions are collected and returned.
Differences in UCBLOGO.md "Workspace".
- **File HAL redone for 7c:** handles, up to 4 files open, reading or
  writing (`hal_fopen/freadline/feof/fputc/fclose`; X16 logical files
  4-7, "@:NAME,S,W" to write). `con_output` sends console output
  (PRINT, PO, ...) to a file: SAVE now, SETWRITE in 7c; the REPL puts it
  back on the screen before reporting an error.
- **Low RAM:** the file routines run from bank 7 behind resident
  wrappers (only hal_fputc/hal_feof resident); numtext.c (3 KB) moved
  from bank 7 to bank 9 to make room; the autoloader's 256-byte name
  buffer on the C stack became txt_a (deepest test C stack 1,042 ->
  922 bytes). C stack room 1,405 (test build 1,251); banks 7 5.1 KB, 9 5.5 KB, 12 7.2 KB.
- Test harness: x16emu -echo copies every CHROUT to the log, file
  writes included, so hal_fputc sends bytes with CIOUT after CHKOUT.

**Done 2026-12-11: 7a workspace primitives** (`src/prims/listing.c`,
new code bank 12 = BANK_WORKSPACE; `tests/workspace.lg` matches UCBLogo
apart from the differences in UCBLOGO.md "Workspace").
- *Tim's choice:* procedures keep their source text, so PO (and SAVE,
  EDIT) give them back as typed. A T_PROC's b field is now
  (formals . (lines . source)), source = (title . body lines) as T_STR
  chains; accessors in parse.h. The REPL captures each physical line
  while a TO is open (repl.c `src_lb`); library files keep none.
- **Bugs found on the way:** the source capture allocates between the
  lines of a multi-line instruction, which the reader had assumed never
  happens — its unfinished list (`rd_head`) is now a GC root; and
  proc_define's new `cons(stored, cons(lines, NIL))` needed `stored`
  protected (both caught by `make gc-stress`). On the X16, PO crashed:
  print_obj was given an output function in bank 12, called after
  print_obj had mapped its own bank. New rule 5 in bank.h: callbacks
  handed to bank-switching resident code must be resident.
- The "is a primitive" list (`redefinable`) moved from bank 1 to
  listing.c (resident wrapper `check_redefine`); bank 1 gained 270
  bytes. pbuf moved to golden RAM $0700 (memmap.h; golden RAM now
  full). Minimum RAM 232 KB (stack banks 13-20, heap 21-52).
- Sizes: C stack room 1,654 bytes; bank 12 6,828 of 8,188.
- x16emu ran 5-8x slower than usual from about 00:45 (the previous
  commit's build too, so not the code; display asleep?). Use a long
  EMU_TIMEOUT then.

**Audit after Step 6 (2026-12-11).** Tim's rule from now on: a focused
audit at the end of every step, and code commented for future
developers and porters. Fixed:
- **GC bug in `POS`** (graphics.c): `cons(fix16_obj(x), cons(y, NIL))`
  — C may evaluate arguments in any order; the host built the inner
  cons first and lost it to a GC inside fix16_obj (`[96.8525] 96.8525`).
  Latent on the X16 (its compiler happened to use the safe order).
  Found with the new **`make gc-stress`** (host: GC before every
  allocation, abort on any use of a freed node); the whole suite now
  passes under it except gc.lg's heap-size check.
- `PLAY`: the space between words could take the length to 256 before
  the next word was copied (2 bytes past the host's buffer; the X16's
  was big enough). Bounded exactly now.
- `tools/check_banks.py`: a jsr or jmp past the end of its own bank's
  code is now an error (jmp wasn't checked); its comment says what it
  can't see (calls to another bank at a coinciding address).
- Loop/CATCH frame sizes were written out in eval.c, unwind.c and
  loops.c; now `LOOP_FRAME`, `CATCH_FRAME`, `XP_LINK` in eval.h
  (byte-identical X16 binary).
- hal.h: sound comments put in order and named correctly; new
  [PORTING.md](PORTING.md) (layers, what a port provides, X16-only
  parts, compiler extensions, checking a port); selftest.h header.

Findings, with Tim's decisions (2026-12-11):
- **Low RAM: done.** `txt_a`/`txt_b` moved to golden RAM $0500-$06FF
  on the X16, shared with PLAY's string: C stack room 1,628 -> 2,140
  bytes. Still resident: `line` 512, `wbuf tbuf pbuf numbuf obarray`
  256 each; golden RAM $0700-$07FF is free.
- STOP during PLAY: **confirmed by Tim**, it stops correctly.
- **Keep in mind** when choosing how to speed up lines: VERA FX line
  drawing (backlog) would clash with the sound interrupt's DATA0
  writes (save/clear FX state in sndirq.s, or pause the queue while
  drawing).
- Whether the KERNAL's IRQ handler preserves r0-r15 (llvm-mos keeps
  callee-saved registers at $0E-$17): x16emu runs the real ROM, so
  real hardware wouldn't tell more; check in the emulator by watching
  writes to $0E-$17 during interrupts. **After Step 7**, with Tim's
  real-hardware run.
- **After Step 7:** per-function comments for arith.c, data.c, logic.c,
  error.c. hal/x16/file.c: CRLF files give an extra empty line
  (harmless), drive 8 is fixed.

**Step 6 is complete (2026-12-10).** Sizes: LOGO.PRG 33,793 bytes, C
stack room 1,628 (test build ~1,430), bank 11 2,443 bytes. Benchmarks
unchanged (nothing new runs unless sound is used: the interrupt is
installed by the first BGTONE). Backlog: FM in the background
(`BGPLAY`, queue FM notes from the interrupt with our own YM writes —
the ROM player can't be called from the interrupt), chords
(`bas_fmchordstring`), more channels/voices, PSG volume/waveform.

**Done 2026-12-11: `PRIMITIVES`** (listing.c): every built-in name,
sorted, with the operators, as UCBLogo; `PRIMITIVEP "+` is TRUE.
`tests/primitives.lg`. Bank 12 had filled up, so DEFINE and COPYDEF
moved to a new `src/prims/define.c` in bank 6.
- **Found (audit):** the emulator test build had been failing the bank
  check (`main` calling bank 11: `snd_shutdown_x16`, a FAR wrapper, and
  `snd_all_off` behind it were inlined), but make left the program in
  place and the next `make emu-logo-test` ran the tests with it. Fixed
  with `noinline` on those and on `err_stopped`, and the Makefile now has
  `.DELETE_ON_ERROR`, so a build that fails a check leaves nothing to
  run. Lesson: every function a FAR wrapper calls, and every wrapper,
  must be noinline (BANKED_ENTRY), or LTO may move code across banks.

**Done 2026-12-11: `FILL` and `LABEL`** (8a, `src/prims/fill.c`, code
bank 13; `tests/fill.lg`). FILL is a scanline flood fill: it paints a
run of the old colour on one row (the HAL's new `gfx_span`, which uses
VERA's auto-increment) and remembers where each run starts on the rows
above and below, on the evaluator stack, so no recursion and no buffer.
LABEL draws with the X16's ISO font, copied from the ROM by
`tools/make_label_font.py` into `font_iso.inc` (public domain:
docs/THIRD_PARTY.md). The turtle's pixel and pen colour come through one
FAR wrapper (`turtle_pixel`); the pixel read (`m0_read`, only FILL uses
it) moved into bank 13 with them. Speed (real X16 speed, `emu_bench.sh`):
filling the whole screen took 8.1 s reading pixel by pixel; the HAL's
`gfx_scan` (one VRAM address, then the data port with auto-increment
or -decrement) brought it to 1.75 s. 1,560 LABEL characters take 3 s.
A hand-written `gfx_scan` loop could be faster again (later, if games
need it; `tests/fill_edges.lg` checks the edges). There are now more than 256
primitives, so the primitive number (`cur_prim`, `nprims`) is 16 bits.
Next: `FILLED colour [instructions]`.

**Done 2026-12-11: `FILLED colour [instructions]`** (8a; `tests/filled.lg`).
A library procedure, lib/LOGOLIB/FILLED.LG, around `.POLYSTART` and
`.POLYEND` (prims/fill.c, bank 13): while recording, the turtle's
`move_to` notes each move's pixel (before wrapping) in `poly_pts`, a
GC root; the REPL stops recording at the prompt. `.POLYEND` fills by
rows with an active-edge table (edges sorted by top row on the
evaluator stack; only the edges crossing a row are looked at) and the
outline is drawn from the turtle bank (`turtle_outline`). Speed: a
360-step circle filled in 2.1 s (0.7 s of it drawing the circle); the
first version, which looked at every edge on every row, took 8.5 s.
Differences from UCBLogo: docs/UCBLOGO.md "FILLED".
- **Code bank 4 is full** (8,136 of 8,188 bytes): `.POLYSTART` moved to
  bank 13 to fit. New turtle code (8b mouse, 8c turtles) must go
  elsewhere, or something must move out of bank 4.
- **Found:** our `AND` and `OR` don't take instruction lists, which
  UCBLogo runs lazily (`or [true] [1 / 0]`). For the backlog.

**Done 2026-12-11: the mouse** (8b; `src/prims/input.c`,
`src/hal/x16/input.c`, both bank 13; `tests/mouse.lg`). `MOUSEPOS
CLICKPOS BUTTONP BUTTON? BUTTON`. The first one used installs our
interrupt (the sound queue's, sndirq.s) and calls the KERNAL's
mouse_config(1, 40, 30); the interrupt's new `mouse_tick` calls the
KERNAL's mouse_get every VSYNC and keeps the position, the buttons and
the last press (and where) in golden RAM $0470, so clicks between the
program's looks aren't lost. The pointer is the KERNAL's sprite 0 with
its image at VRAM $13000, so the turtle moved to sprite 1 and its
images to $18400. The editor turns sprites off, so the pointer hides
there. Host: a still mouse from LOGO_MOUSE="x y buttons" (default the
centre, where the X16's starts). Resident cost 127 bytes.
- **KERNAL interrupt vs llvm-mos's registers, rechecked (x16-rom r49
  source):** the KERNAL's interrupt mouse code (mouse_scan,
  mouse_update_position, sprite_set_position) uses only r0-r1 ($02-
  $05), pushed and popped around it; our callee-saved $0E-$17 (r6-r11)
  aren't touched. mouse_tick saves r0-r1 around its own mouse_get too.
- **Found:** golden RAM isn't cleared at start-up, so `ms_on` began as
  garbage and the mouse was never started (MOUSEPOS gave [1755 5435]);
  hal_init clears it now.
- **To try with a real mouse** (Tim is on a trackpad 2026-12-17..28;
  checked in x16emu only at the start position): moving gives MOUSEPOS
  in turtle coordinates; a left click makes BUTTON 1 once, then 0;
  right click 2; middle 3; BUTTONP true while held; CLICKPOS where the
  click was; a quick click inside a long drawing still shows in BUTTON;
  the pointer hides in the editor and comes back; BYE hides it.
  Example: `forever [if buttonp [setpos mousepos]]` draws with the
  mouse.

Tim confirmed the mouse on the trackpad (moving, left button, drawing
with `forever [if buttonp [setpos mousepos]]`).

**Done 2026-12-11: joysticks** (8b; `src/prims/input.c`,
`src/hal/x16/input.c`, bank 13; `tests/joystick.lg`). `JOYSTICK n`
(buttons held, as a list of words), `JOYSTICKP n` / `JOYSTICK? n`.
Ours (UCBLogo has none); 0 is the KERNAL's keyboard joystick, 1-4 the
controller ports; the KERNAL reads them in its interrupt (only $9F01
port pins and its own variables: nothing of ours). `make run
RUN_FLAGS=-joy1` puts a game controller (Tim: the Xbox controller) on
joystick 1 in x16emu. The tests see none connected (as the host).
Bank 13 is nearly full (7,691 of 8,188); resident 98 bytes (the KERNAL
call), C stack room 1,295.
- **To try:** `forever [show joystick 1 wait 10]` with the controller;
  then 0 with the keyboard keys. Which physical button shows which
  name (the emulator maps by position, SNES layout). **Watch for:** the
  keyboard joystick's keys also go to Logo's keyboard buffer, so after
  STOP they may appear at the prompt (arrows recalling history). If
  that's a nuisance, empty the buffer when a program stops.
- Tim confirmed joystick 0 (keyboard) with `make run`. Once STOP
  (Ctrl+C) didn't stop `forever [show joystick 0 wait 10]`; it worked on
  the next try (maybe the KVM switch). **If it comes back:** the
  KERNAL's STOP flag (kbdbuf.s `stkey`) is cleared by the next key put
  in the buffer, so a key auto-repeating could hide a STOP between our
  looks; the fix would be to latch STOP in our VSYNC interrupt (one key
  per frame, so none slips by), with the interrupt installed at start.

**Resume here (2026-12-16):** 8a and 8b are done, hand-tests included
(joysticks 2026-12-15; the real-mouse list above waits until after
Dec 28). Working on step 1 of the agreed order (below, "Missing UCBLogo
names"): room.
- *Done 2026-12-16: primitive names out of resident RAM.* New code bank
  14 (BANK_NAMES; minimum RAM 240 -> 248 KB). The table entries moved
  to `src/prims/prims.def`, included by `table.c` (the resident table,
  now holding each name's offset) and `names.c` (the names, in bank 14);
  `names.h` gets the offsets at compile time (offsetof on a struct with
  one member per entry, named after its line), so `prims[]` stays const.
  Code reads a name with `prim_name(i)`, which copies it out of the bank.
  C stack room 1,295 -> 3,032 bytes; bank 14 has 1,802 of 8,188 used.
  Host tests 51/51, emulator 46/46 (2 MB and 512 KB), emu-test passes.
- *Next: the compiler's float and 64-bit helpers* (`__mulsf3`,
  `__addsf3`, `__divsf3`, `__floatsisf`, `__floatunsisf`, compares,
  `__muldi3` ...): about 5.3 KB of resident code, called from banks 2, 9,
  10 and some resident code (`num_to_int`, `arg_fix16`). Moving them
  means gathering their callers into one bank or calling them through
  FAR wrappers; measure speed (perf gate) before keeping it. Integer
  division helpers are another ~2.8 KB but hot: leave them.
- *8c, first part done (2026-12-16): TELL, WHO, 32 turtles.* Design
  below ("8c design"). Turtle n is sprite n; HAL `spr_set(n, x, y, k,
  visible)` replaces spr_show/spr_move/spr_heading (no state per
  sprite in the HAL). The current turtle's state is `turtle_cur`
  (resident struct, turtle.c, bank 4 code unchanged apart from that);
  the others wait in bank 14 (`services/turtles.c`, section
  .bank14.data: data written at run time in a code bank, so only bank
  14 code touches it); `turtle_select(n)` swaps. Per-turtle primitives
  are TRT in prims.def (bank field BANK_TURTLE_EACH = 15, not a real
  bank); `prim_call` runs them for each told turtle (far.c
  turtle_each); FILL/LABEL/FILLED select the first told turtle first
  (turtle_first). A hidden turtle's moves skip the sprite (as before:
  without that, `circles` bench was 22% slower). Bench vs before:
  squares 1.03-1.04 (1.03-1.04), circles 1.24-1.26 (1.24), circle_st
  0.76-0.77 (0.75). Resident cost 157 bytes (C stack room 3,032 ->
  2,875); bank 4 8,054 of 8,188; bank 14 3,428. `tests/turtles.lg`
  (host 52/52, emulator 47/47); screenshot checked four turtles on the
  X16 build.
- *8c, second part done (2026-12-16): ASK and EACH.* Loops in
  prims/loops.c (bank 8) sharing CTL_ASK (ASK has 2 inputs, EACH 1).
  To free control codes, WHILE UNTIL DO.WHILE DO.UNTIL now share
  CTL_WHILE and are told apart by name (prim_name, as IFTRUE/IFFALSE):
  2 codes left for Step 9 (WHEN). The frame's f1 is the told turtles
  (WHO's value), put back by finish(), by x_undo (unwind.c: errors,
  THROW) and by drop_x (eval.c: STOP/OUTPUT leaving a procedure).
  `turtles_set(x, show)` / `turtles_who()` (far.c -> tell.c) let other
  banks tell turtles. A loop's value is now loop_arg at LA_DONE
  (NOVALUE except ASK, which outputs like RUN). Resident cost 96 bytes
  (C stack room 2,779); bank 8 7,050; bank 14 3,489. Benchmarks
  unchanged (whileloop 2.40-2.41 / 2.40-2.42 before; forloop, foreach,
  squares the same). tests/turtles.lg covers both; host 52/52,
  emulator 47/47.
- *8c, shapes done (2026-12-16).* Decided with Tim: user shapes 1-32,
  16x16, 8 bpp (any colours), no turning; the triangle as a second
  turning shape (visible among many turtles), 18 headings (every 20
  degrees: VRAM and bank 5 have no room for 36 beside 32 full-colour
  shapes); Atari's 8x16 bit shapes through the library's ATARI.SHAPE
  (loaded only when used), each bit two pixels wide. VRAM (vera.h):
  triangle $13100, shapes 1-9 $13A00, 10-32 $19600 (both 256-aligned).
  `tools/make_sprites.py` draws the triangle (white outline, dark grey
  edge) after the turtle in TURTLES.BIN (6,912 bytes; the turtle's
  images unchanged). HAL: image numbers in spr_set (SPR_IMG_TRIANGLE
  36, SPR_IMG_SHAPE 64), `spr_shape_put_row/get_row`; sums in 32-byte
  units keep it small. SETSH/SHAPE are per-turtle (bank 4, via
  shape_arg/shape_obj in bank 14); PUTSH/GETSH in prims/shapes.c.
  Resident cost 287 bytes (C stack room 2,492); bank 4 8,130 of 8,188
  (nearly full again), bank 5 6,912, bank 14 4,809. tests/shapes.lg;
  host 53/53, emulator 48/48; screenshot checked on the X16 build.
  `tools/emu_screenshot.sh` now copies LOGOLIB too.
- *Found on the way (to do):* UCBLogo's AND and OR take instruction
  lists as inputs and run them only when needed (`(and "false [print
  "x])` prints nothing); ours says "and doesn't like [...] as input".
- *8c is complete.* Later for shapes: an editor (Atari EDSH), other
  sprite sizes, turning shapes. **Tim's note (2026-12-16): flips and 90
  degree turns for custom shapes, in slower non-resident code.** VERA
  flips a sprite for free (H/V bits in its attributes: one more
  per-turtle setting, no VRAM); 90 degree turns as library functions
  on rows (ROTATE.SHAPE, FLIP.SHAPE: rows in, rows out, e.g. `PUTSH 2
  ROTATE.SHAPE GETSH 1`), loaded only when used. With the flips, two
  images give four directions: 0 as is, 180 both flips, 90 and 270 the
  turned copy with one flip.
- *Done 2026-12-16: drawing without a turtle* (the "To return to soon"
  item above). Tim chose screen pixels: (0, 0) top left, y down.
  `LINE x1 y1 x2 y2 (colour)`, `SETPIXEL x y (colour)`, `PIXEL x y`
  (-1 off the screen), `FILLAT x y (colour)`; colour defaults to the
  first told turtle's pen; positions rounded, within +-8191 (so the
  line routine's sums fit in 16 bits: no clipping code needed, off-
  screen pixels are skipped). prims/draw.c in bank 14; they reach
  m0_line (bank 4), gfx_read and FILL's flood (bank 13, now
  fill_at_impl, shared with FILL) through gfx_line_far, gfx_read_far,
  fill_at (far.c). Resident cost 70 bytes (C stack room 2,422); bank
  13 7,784, bank 14 6,122. tests/draw.lg (the X16's screen checksum
  matches the host's); host 54/54, emulator 49/49.
- *8d, the 640x480 4-colour mode (2026-12-16).* Decided with Tim: one
  turtle step = 1 pixel (+-320 x +-240); SETRES 320/640 with HIRES/LORES
  aliases; black/white/red/cyan to start, SETHIRESCOLORS [c1 c2 c3 c4]
  picks any four (our name: UCBLogo's SETPALETTE n [r g b] is another
  thing); dithering on by default, SETDITHER "false for the nearest.
  - *Design.* hal/hires.c is shared by host and X16 (X16: code bank 15)
    and draws through hal/hires_io.h (VRAM as a byte stream, palette),
    so both make the same bytes and screen checksums compare them. The
    four are palette entries 240-243 (layer 0 palette offset 15; saved
    and put back by LORES); pens 240-243 are solid and PIXEL gives
    240-243. A pen colour's 4x4 Bayer pattern (one VRAM byte per row)
    is the best mix of two of the four in sixteenths (weighted RGB
    distance; worked out on a colour change). FILL with a pattern that
    holds the colour filled over: flood in a solid temporary colour,
    noting the runs (a heap list), then paint the pattern over them
    (prims/fill.c fill_at_impl).
  - *HAL shape changed:* the gfx_mode table of function pointers is
    gone. Each gfx_* routine is one function that checks gfx_m: on the
    6502 indirect calls at every call site cost far more (bank 4 and 13
    overflowed). gfx_plot/gfx_line are now resident stubs into bank 15
    (lo-res's too: they moved out of full bank 4, which has 617 bytes
    free now); read/span/scan/leaves/solid stay in bank 13 and go on to
    bank 15 in hi-res. The turtle-free LINE calls gfx_line directly.
  - *X16 display:* scale 128 and layer 0 as a 640-wide 2 bpp bitmap
    (x16/screen.c); the KERNAL's text map is 128 cells wide, so the
    console just becomes 80x60 (con_resize; 10-row split strip), MORE's
    page follows (con_more_cols/rows), the mouse range follows. Sprites
    show at half size (VERA scales them with everything).
  - *Moves for room:* mouse/joystick code (prims/input.c, x16/input.c)
    bank 13 -> 15; BANK_TURTLE_EACH is now bank 0 (only CTRL entries
    had it). The sine table is 16-bit. Minimum RAM 256 KB (bank 15).
  - *Found and fixed:* the dither distance squared an int16 in `int`
    (16 bits on the 6502, 32 on the host): patterns differed. Checked
    all 256 colours' patterns host vs X16: identical.
  - *Resident cost* ~600 bytes in all (C stack room 2,422 -> 1,826):
    stubs into bank 15 (~250), the console's variable size (~250, the
    compiler can't fold the sums; whole-row loops now always do 80
    cells to claw some back). To recover later.
  - *Speed* (emu_bench, before -> after): squares 1.02-1.04 -> 0.97
    (the lo-res pixel inlined into the line loop, now in bank 15),
    circles 1.27 -> 1.28-1.30, circle_st 0.75-0.78 -> 0.80-0.81 (a mode
    check and bank switch per move). Tests: host 55/55; emulator all
    pass, gc.lg only at normal emulator speed (40 s; it timed out at
    189 s while the emulator ran 5-8x slow, as the old build did, 345
    s). tests/hires.lg's picture checksum matches host and X16.
  - *Limits:* a patterned area can't be refilled as a whole (its
    pixels of one colour aren't joined), as on 8-bit machines; the
    host's PPM now uses the full 256-colour palette.
- **Done 2026-12-16: 8e the ROM cartridge** (Tim has a physical card
  on order). `make cart` -> build/x16/LOGO.CRT (x16emu -cart) and
  LOGO.BIN (raw from bank 32: x16emu -cartbin, or for programming the
  card); `make run-cart`; `make emu-cart-test`.
  - *Layout:* bank 32 is src/hal/x16/cart/boot.s (cart.ld): "CX16",
    the entry at $C004, a header at $C007 ("LOGO", the places of
    LOGO.PRG, LOGO.BNK, the library directory, and _start), vectors to
    an RTI. From bank 33 a page-aligned stream (tools/make_cart.py):
    LOGO.PRG, LOGO.BNK, the library (directory, then files). 192 KB,
    banks 32-43.
  - *Boot:* the KERNAL (r49 boot_cartridge) calls $C004 with
    interrupts off after setting up screen, sound and DOS; Shift skips
    it. boot.s copies a 114-byte copier to $9E00 (make_cart checks
    LOGO.PRG ends below), which copies LOGO.PRG to $0801 and LOGO.BNK
    to RAM banks 1-15 with interrupts off, maps the KERNAL back, CLI,
    and jumps to _start (taken from the PRG's SYS stub). BYE returns
    to the KERNAL, which starts BASIC.
  - *Knowing:* make_cart patches the cartridge's copy of LOGO.PRG:
    `hal_code_source` (x16/system.c, volatile, initialised 'D') becomes
    'C', and hal_load_code then skips loading LOGO.BNK (the signatures
    are still checked). Chosen over a golden-RAM marker, which cost
    ~130 resident bytes once LTO reshuffled main.
  - *Library from ROM:* x16/file.c: a file opened to read that isn't
    on the drive (or no SD card) is looked up in the cartridge's
    directory (case ignored); an SD copy wins. cartrom.s cart_get
    reads a byte with SEI around the ROM-bank switch (a cartridge bank
    has no IRQ handler) and steps the place. in_use[] now says drive or
    cartridge; one next_byte() serves both in freadline/fgetc.
  - *Moves:* the file HAL went from bank 7 to bank 15 (BANK_FILES);
    the directory listing (DIR/FILES/DIRS) split out to x16/dir.c and
    stays in bank 7 (both didn't fit bank 15); dos_status() is in
    x16/dos.h, one copy per bank. Their string constants are now banked
    too. Bank 15 has 454 bytes free, bank 7 ~580.
  - *Cost:* resident 27 bytes (C stack room 1,826 -> 1,799).
  - *Not done:* FILES/DIR don't list the cartridge's library (needs
    room in bank 7); dir.lg is left out of emu-cart-test for that. An
    NMI while a cartridge bank other than 32 is mapped would crash
    (no vectors there; only for a few cycles at a time).
  - *For the real card:* which card it is decides how LOGO.BIN gets
    written (programmer or its own flasher); the image starts at bank
    32. Untested on hardware so far.
- **Done 2026-12-16: the Step 8 audit** (with Tim's make-every-command-
  fail checks; code, comments and docs; optimisations).
  - *Failure checks:* a script of ~170 bad calls (tmp/audit/fail.lg,
    not kept: every Step 8 primitive with wrong types, ranges, list
    shapes and counts; FILLED/ASK/EACH with errors, THROW and STOP
    inside; LOAD/SAVE/OPENREAD on missing files and folders, too many
    files open, CLOSE/SETREAD of unopened ones; sound) on host and X16:
    the same output on both, every error named the right input, and
    after all of it no file was open and the turtle state was as left.
    STOP (host, SIGINT) inside ASK, EACH, FILLED, FILLAT, PUTSH/GETSH
    and hi-res LINE loops: stops, told turtles back, next line runs.
    Nothing crashed with a wrong bank mapped. Found nothing to fix;
    noted: a THROW caught inside FILLED leaves recording on until the
    prompt (bounded by POLY_MAX; harmless); TONE with a duration or
    frequency <= 0 does nothing (by design).
  - *Resident room 1,799 -> 3,996 bytes of C stack:*
    - src/hal/x16/float.c replaces compiler-rt's int->float and float
      compare helpers (__floatsisf 914 bytes, __floatunsisf 852,
      __lesf2 & co 280, __gesf2 321, __unordsf2 95 -> ~560 in all).
      Same results: tools/test_float.c (run by make test) checks 8 M
      conversions and 12 M compares (NaN, inf, +-0, denormals) against
      the host. Speed: float-heavy benches 4-8% faster, the rest the
      same (all 18 tests/bench within noise).
    - The placeholder arrow sprite (272 bytes + its loop) is
      SELFTEST-only: LOGO.PRG loads the real images before showing any.
  - *Comments/docs fixed:* stale "mode table" wording (hires.c,
    hires.h), mouse/joystick bank (hal.h: 15, not 13), FILL's header
    (patterns in 640x480), an orphaned comment in fill.c, turtle state
    size (16 bytes), per-turtle state lists (turtle.h, UCBLOGO.md: also
    shape), PIXEL ranges in 640x480 (UCBLOGO.md), PORTING (shapes must
    be stored; mouse/joystick without hardware), hal.h's files note
    (cartridge). README's turtle section is now a list (it was one
    paragraph), with SHAPE and GETSH added.
  - *Redundancy:* show_graphics shared within bank 14 (draw.c,
    screen.c). Kept on purpose: the per-bank copies of show_graphics
    (bank 4) and x_ctl (eval.c, unwind.c) - banks can't call each
    other; PUTSH checking all rows before writing any; gfx_plot, used
    only by WRAP's per-pixel wrapped line (drawing it as one gfx_line
    per screen tile would be slower for long moves).
  - *Still open from the float note above:* __mulsf3, __addsf3,
    __divsf3, __fixsfsi (~1.5 KB together) and the 64-bit helpers
    stay; with nearly 4 KB of room now there's no pressure.
- **Done 2026-12-16: the cheap names** `BURIED`, `CLEARTEXT`/`CT`,
  `CURSOR`, `SETCURSOR` (UCBLOGO.md "The text window and BURIED";
  tests/textwin.lg). HAL: con_clear_text, con_cursor, con_set_cursor
  (hal.h); the host keeps the X16's cursor model so tests agree. Found
  on the way: con_resize left the text window's top row as it was in
  FULLSCREEN (fixed). Cost: resident 40 bytes (C stack room 3,956);
  bank 14 +594 (con_* inlined into the primitives; ~700 free), bank 12
  ~160 free. Primitives 293 -> 298.
- *Next:* the pen and graphics names, after 8c/8d (agreed order, item
  3 below): pen modes and size, BG/PALETTE, TOWARDS, ARC.

**8c design: multiple turtles (agreed with Tim, 2026-12-16).** Modelled
on Atari Logo (1983; checked in its Reference Manual, archive.org
"AtariLOGOReferenceManual", pp. 24-47, 102-115, 192-204), because its
hardware-sprite turtles suit games. UCBLogo has none of these names, so
no clashes; list them in UCBLOGO.md as additions.
- *Turtles 1-32* (Atari: 0-3). Turtle n is VERA sprite n (sprite 0 is
  the mouse pointer). Turtle 1 is the one Logo starts with. 32 to begin
  with; bigger games or simulations can write their own helpers.
- *Commands for 8c:* `TELL n` / `TELL [list]` (who later commands go
  to; Atari: the first TELL to a turtle also shows it; `TELL [1 1 1 1]
  FD 10` moves turtle 1 four times), `WHO` (the number or list; inside
  EACH, the turtle whose turn it is), `ASK n [list]` (runs the list
  for those turtles without changing TELL; all turtles do the first
  instruction, then the second...; outputs what the list outputs, e.g.
  `SETH ASK 1 [HEADING]`), `EACH [list]` (each current turtle runs the
  whole list in turn: `EACH [SETH 90 * WHO]`). Per-turtle state:
  position, heading, pen (up/down/colour), shown, shape.
- *Shapes:* Atari `SETSH n` / `SHAPE` (0-15, 0 the turtle; 1-15 blank),
  `PUTSH n [16 numbers]` / `GETSH n` (16 rows of 8 bits), `EDSH n` (an
  editor). Ours: turtles stay 16x16 4bpp; user shapes may be any VERA
  size; accept Atari's 8x16 one-colour lists as a compatible form.
  All turtles share TURTLES.BIN's 36 headings (4.5 KB of VRAM), so 32
  turtles cost no more VRAM than one. A user shape is one image (no
  turning) or a set of turned images; flips can save some.
- *VERA sprites:* 128; width and height each 8/16/32/64; 4bpp (palette
  offset) or 8bpp; 8 bytes of attributes each (VRAM address 32-byte
  aligned, mode, x/y 10 bits, collision mask 4 bits, depth, flips, size,
  palette offset). No rotation. There is a per-scanline sprite pixel
  budget: check the exact figure in the VERA docs before relying on many
  large sprites on one line.
- *Code:* commands, per-turtle state and shapes in C in bank 14 (~6 KB
  free); `EACH` and perhaps the shape editor could be Logo library.
- **Step 9, not 8c (Tim): speed and events.** Atari `SETSP n` / `SPEED`
  (steps per 16/60 s, -200..200, the turtle moves by itself), `WHEN
  cond [list]` / `WHEN cond []`, `COND`, `TOUCHING t1 t2`, `OVER t pen`,
  `POD`/`PODS` (Atari numbers events 0-21: 4 turtles x 3 pens, 6
  turtle pairs, joystick button/move, once a second; demon 0 has
  priority; CS, an error or EDIT clears them). Ours: no number table
  (32 turtles, 256 colours); e.g. `WHEN [TOUCHING 1 2] [...]`,
  `WHEN [OVER 1 red] [...]`. Movement and collision checks in 6502
  assembly in the 60 Hz interrupt (VERA's sprite collisions only say
  which mask groups touched, so narrow them down in software; OVER
  reads the pixels under the turtle). *Drawing trails (Tim's idea):*
  the interrupt only moves the sprite and position (fixed point) and
  sets a flag when the pen is down; the evaluator, between instructions
  (the same check WHEN uses), and WAIT draw the line from the last
  drawn point to the turtle. A straight move at a fixed heading gives
  the same line however many frames it covers; the trail may lag a
  frame or two, and the interrupt never touches VERA's address
  registers for drawing.

**Done 2026-12-16 (see the 8c notes above); kept for the record. To
return to soon (Tim, 2026-12-11): drawing without the turtle.**
Tim asked whether there is a line primitive independent of the turtle
(Bresenham x1 y1 to x2 y2) and whether FILL is independent of it.
- *As built:* the HAL has turtle-free `gfx_line(x0, y0, x1, y1, colour)`
  (Bresenham, clipped; `src/hal/hal.h`, `src/hal/x16/gfx.c` `m0_line`)
  and `gfx_plot`, `gfx_read`, `gfx_span`, `gfx_scan`. Logo has no
  command for them: lines come only from turtle moves
  (`PU SETXY x1 y1 PD SETXY x2 y2`, through `turtle.c` wrapped_line /
  clipped_line, which apply the pen and WRAP/WINDOW/FENCE).
- *FILL:* the algorithm in `src/prims/fill.c` (row-at-a-time flood,
  pending pixels on the evaluator stack) needs only a seed pixel and
  a colour; the command `p_fill` takes both from the turtle (its pixel
  via `turtle_pixel`, the pen colour), as UCBLogo. `FILLED` and `LABEL`
  also use the turtle.
- *Proposed (not yet agreed):* `LINE x1 y1 x2 y2` (optional colour,
  else the pen colour), `SETPIXEL x y colour`, `PIXEL x y` (outputs
  the colour), `FILLAT x y colour` — thin wrappers over the HAL; split
  p_fill into a seed+colour routine the turtle FILL and FILLAT share.
  None of these are in UCBLogo (note in UCBLOGO.md if added).
- *To decide with Tim:* screen pixels (0-319 / 0-239, y down; carries
  straight to 640x480 and suits Step 9 games and tiles) or turtle
  coordinates (origin centre, y up; consistent with SETXY). Possibly
  both (e.g. a mode, or `.`-prefixed pixel versions). Whether they
  obey WRAP/WINDOW/FENCE (suggest: no, just clip).
- *Where:* banks 4 and 13 are nearly full: this goes in the new bank 14
  with 8c, or as an extra checkpoint after it. Tests: host golden tests
  with screen checksums (same Bresenham walk on host and X16), and the
  usual make-every-command-fail error checks.

**Missing UCBLogo names (Tim, 2026-12-14; from his usage notes:
"cursor, setcursor, buried").** Compared names only: `src/prims/table.c`
+ `lib/LOGOLIB/` against 6.2.5's `init.c` table + `logolib/`. 167 of
~440 UCBLogo names are absent here; ~45 of those don't count (infix
operators and `TO`, handled by the parser; the object system, only
with `--enable-objects`; wxWidgets-only window/font/picture commands).
About 120 real gaps (~70 features, many are aliases):
- *Text screen:* `SETMARGINS SETTEXTCOLOR SETTC STANDOUT` (CLEARTEXT CT
  CURSOR SETCURSOR done 2026-12-16)
- *Workspace:* (BURIED done 2026-12-16; the rest, SAVEL last, done
  2026-12-18) `BURYALL BURYNAME UNBURYALL UNBURYNAME NAMELIST PLLIST
  PON POPL SAVEL`
- *Debugging:* `TRACE UNTRACE TRACED TRACEDP STEP UNSTEP STEPPED
  STEPPEDP PAUSE CO CONTINUE`
- *Control:* `GOTO TAG RUNRESULT CASE COND .MAYBEOUTPUT ?` (`?1` slot)
- *Pen:* `PENPAINT PPT PENERASE PE PENREVERSE PX PENMODE PEN SETPEN
  PENSIZE SETPENSIZE PENPATTERN SETPENPATTERN`
- *Other graphics:* `ARC TOWARDS BG BACKGROUND SETBG SETBACKGROUND PALETTE
  SETPALETTE SCRUNCH SETSCRUNCH REFRESH NOREFRESH LABELSIZE SETLABELHEIGHT`
- *Files:* `FILE?` (FAT can't name its library file; bank 7 full)
  (DRIBBLE NODRIBBLE READRAWLINE ERASEFILE ERF FILEP PREFIX SETPREFIX
  done 2026-12-18; EDITFILE 2026-12-19; OPENUPDATE READPOS SETREADPOS
  WRITEPOS SETWRITEPOS 2026-12-20)
- *Bits:* `BITAND BITOR BITXOR BITNOT ASHIFT LSHIFT`
- *Parsing/words:* `PARSE RUNPARSE RAWASCII BACKSLASHEDP BACKSLASHEDQ
  VBARREDP VBARRED? QREST`
- *Misc/host:* `TIME RERANDOM ARITY GC HELP SHELL SETEDITOR SETLIBLOC
  SETHELPLOC SETTEMPLOC SETCSLSLOC CSLSLOAD FULLTEXT LINEP .SETSEGMENTSIZE`
- **Lower priority, to discuss with Tim (decided 2026-12-14):** macros
  (`.MACRO .DEFMACRO MACROP MACRO? MACROEXPAND`, backquote; done
  2026-12-19, see docs/UCBLOGO.md "Macros", guide chapter 37). Keep
  them as they are (Tim, 2026-12-26): there for advanced users to
  explore computer science ideas, but core control structures stay
  primitives so the core runs quickly. The
  object system (`ASK TALKTO KINDOF ONEOF HAVE SELF PARENTS SOMETHING
  ...`) is left out (Tim, 2026-12-26): optional even in UCBLogo, little
  used, and costly here; multiple turtles are the Logo-style answer.
- **Clash with the rest of Step 8:**
  - *Resident room is the shared limit.* Every primitive costs 8 bytes
    of resident table (its name is in bank 14 since 2026-12-16). C stack
    room is 3,032 and the build fails below 1,024: room for the names,
    but the code behind them must go in banks, not resident RAM.
  - *Pen and graphics names belong with 8c/8d:* pen mode, pen size, BG,
    PALETTE, TOWARDS and ARC are per-turtle state (8c) or depend on the
    640x480 4-colour mode (8d). Do them with or after those.
  - *Text screen:* `SETCURSOR`/`CURSOR`/`SETMARGINS` depend on the text
    area's size, which 8d's mode changes; small, decide the coordinate
    range with 8d in mind.
  - *Independent of Step 8 (only room and a code bank):* bury, trace/
    step, bit ops, `TIME`, files, parsing.
  - **Agreed order (Tim, 2026-12-14):** 1. 8c's code bank 14, and free
    resident room (e.g. primitive names out of resident RAM). 2. The
    cheap ones: `BURIED`, `CLEARTEXT`/`CT`, `CURSOR`, `SETCURSOR`.
    3. Pen and graphics names after 8c/8d. Work resumes in a day or two,
    after Tim's usage limit resets.
  - **SORT (2026-12-14; done in C 2026-12-18, see the top):** `examples/sort.lg`, a general merge sort
    (any values, optional before-test; identical to UCBLogo). Tim: move
    it to `lib/LOGOLIB/` after the memory work and the choice of which
    functions to rewrite in assembly. (Not a UCBLogo command: UCBLogo
    has no SORT; "identical" means the procedure gives the same output
    in both.)
    *Measured 2026-12-17* (X16 emulator, TIMER, 200 items, ms): MAP
    [? + 1] 750, FILTER 700, FIND 600, REDUCE "SUM 617, MAP.SE [list ?
    ?] 2783; FOREACH with the same template 333 (the floor: ~1.6 ms an
    item just to run a template), a hand-written Logo loop 517. SORT:
    200 numbers 13967, 100 numbers 6183, 200 words 22017; with "LESSP as
    the test still 11383, so the merge in Logo (~7 ms a step), not the
    comparison, is most of it. Order of gain: SORT as a primitive (most
    of 14 s gone with the default order; a template test still costs
    ~1.2-1.9 ms a comparison), then MAP/FILTER/FIND/REDUCE (~2x, bounded
    by the template), MAP.SE (~4x).
  - **Joysticks hand-tested (Tim, 2026-12-15): done.** Switch and Xbox
    controllers together (`RUN_FLAGS="-joy1 -joy2"`), and the keyboard
    joystick's keys. x16emu maps by position (SDL A/B/X/Y -> SNES
    B/A/Y/X), so at first A/B and X/Y came out swapped on both. With
    `SDL_GAMECONTROLLER_USE_BUTTON_LABELS=0` the Switch reports its own
    letters; the Xbox has every button in the SNES place, with the
    Xbox letters the other way round (expected; not ours to fix). Written
    up in README, "Running in the emulator".

**Later (Tim, 2026-12-11):** 8a's FILL is solid only (UCBLogo). Look
again at **pattern fills** (an 8x8 tile of colours; also the dithering
the 640x480 4-colour mode needs), **bitmap fills** (needs picture
loading), and **procedural fills** (colour from a Logo expression of
x, y). Game ideas for Step 9 once the game loop exists: an original
area-claiming game with Qix-style mechanics (claiming = flood fill;
patterned fills for claimed areas), and point-and-click adventures in
the SCUMM style (patterned and dithered backgrounds, a parser or verbs,
rooms as property lists). Our own names, art and levels, not copies.

**Plans (Tim, 2026-12-11):** code bank 13 added (BANK_GRAPHICS2, for
Step 8; minimum RAM 240 KB, checked: 232 KB is refused). The real
hardware run waits until December 28 or after. Step 8 next, starting
with 8a FILL and LABEL. After Step 8: discuss the backlog (editor F1
Help / F3 Find / F5 Load, Shift selection, LIBRARY reading folders,
speed: MAP/FILTER in C, faster lines) together with Forth (PLAN §11).

**Fixed 2026-12-11: an unclosed `(` failed silently** (Tim, in
drawtriangles.lg: an open parenthesis on a line with a comment). Two
bugs: (1) an open `(` made the reader continue the instruction onto the
next lines, so a procedure's END and everything after it became part of
it, silently; now an END line inside an unfinished instruction is
UCBLogo's error "END inside multi-line instruction [in name]" (repl.c,
also at top level and while LOADing). (2) At the end of the input an
instruction with only a ( open was passed on, but reader_parse hadn't
set *out (only for a complete one), so the caller got a stale value:
"Internal error: bad token" or nothing; now *out is always the
instruction so far, and the parser reports "')' missing".
`tests/unclosed.lg` matches UCBLogo but for `RUN [print (sum 1 2]`.

**Done 2026-12-11: `MORE`** (Tim's idea): `more print primitives` pages
everything the rest of that line prints. Pager in `hal/con.c` (shared,
so host and X16 print the same and tests/more.lg runs on both): rows of
40, 29 a page, `-- more --` then Space (page), Return (line), STOP/Esc/q
(drop the rest, stop the program via hal_stop_key). On the text screen;
off at the next prompt or error; files and the editor aren't paged.
- Low RAM: the test build had fallen under its 256-byte margin; its
  end-of-run reports (main.c) moved to bank 9 behind `test_reports`
  (test build 1,266 -> 1,692 bytes of room). C stack room 1,616.
- *Needs Tim at the keyboard:* `more print primitives`, Space, Return,
  STOP.

**For the next audit (Tim, 2026-12-11):** make every command fail in
several ways and check it recovers, especially the ones that go
through the HAL (files, streams, LOAD/SAVE, DIR/FILES, EDIT, sound,
the editor screen): bad inputs, missing files and folders, full disk or
too many files open, errors in the middle of the work (inside SAVE's
printing, a library file's TO, a folder listing), STOP pressed during
it. On the X16 in particular: an error with the wrong bank mapped
crashes there and nowhere else (SAVE's handler, found 2026-12-11).
After each: the next command works, files are closed, output is on the
screen, the current folder is unchanged.

**Done 2026-12-11: LOAD and SAVE list the procedures** (Tim): `x defined`
/ `x saved` for each, unless `(LOAD "f "quiet)` / `(SAVE "f "quiet)`
(table.c `quiet_arg`; LOAD.LG checks its input itself for a clean
message). EDIT stays silent.
- **Found:** SAVE's error handler (since 7b) passed errors on with a
  plain longjmp, leaving bank 12 mapped for the REPL (bank 7): any error
  while saving crashed the X16 into garbage code. Shown by the new
  `(save "f [loud])` test. Fixed with `err_rejump` (error.c, resident:
  maps the outer handler's bank first), also used by the file reader;
  bank.h rule 6.
- **Code banks are nearly full:** 12 has ~210 bytes free, 7 ~430, 1
  ~80, 6 ~680. Before adding more workspace or file commands, split
  listing.c (contents, sorting, ERASE, FILES/DIRS/DIR to another bank,
  with wrappers for printout's use of contents) or add code bank 13
  (minimum RAM 240 KB).

**Done 2026-12-11: `DIR FILES DIRS`** (Tim). HAL `hal_dir_open/next/close`:
X16 reads CMDR-DOS's listing (`$:pattern=D`, the BASIC-program format
of DOS"$; logical file 11, bank 7). A folder is listed by `CD:path`
first and `CD:..` per part after: x16emu's host filesystem ignores
paths in the listing command (`$//path/:` and `$:path/` both gave
nothing). If an error stopped a listing halfway (out of space), Logo
would stay in that folder. Host: opendir + fnmatch with case folded. Sorted in Logo (listing.c), so the order is the same
everywhere. `tests/dir.lg` lists only LOGOLIB/ (the top folder holds
what other tests wrote). Bank 7 filled up, so streams.c moved to bank 10
(it only calls resident code). Bank 12 now has 159 bytes free.
*Needs a real SD card:* `dir`, `(dir "*.lg)` and a folder listing.

**Done 2026-12-11: `LIBRARY`** (Tim chose an index file over reading the
folder at run time): `lib/LOGOLIB/INDEX.TXT`, made by
`tools/make_lib_index.py` from each file's name and first comment line
(helpers LIB.* left out), rebuilt by make when a library file changes
and committed; `LIBRARY.LG` reads the names with READWORD and puts the
reader back. The usage lines are there for a later HELP / F1.
`tests/libindex.lg`. Later, if users add their own library files:
read the folder instead (needs directory reading in the HAL).

**Step 5 is complete (2026-12-09).** Next, in order:
1. Step 7 (PLAN §8): editor, SAVE/LOAD, workspace primitives, file
   streams, friendly errors. Code bank 11 (sound) has 5.7 KB free.
2. On hold (Tim, 2026-12-09): the next speed step (evaluator inner loop
   in assembly, est. 1.5-2x; C MAP/FILTER/FIND/REDUCE ~2x for those;
   Forth as a separate language project).

**How to work (set up 2026-12-08):**
- Reference interpreter: UCBLogo 6.2.5 at `~/opt/ucblogo/bin/ucblogo`
  ([UCBLOGO.md](UCBLOGO.md)). Probe behaviour with small .lg files
  before deciding; don't trust memory or the manual alone.
- `make emu-logo-test` prints each test's C-stack and 6502-stack peaks;
  anything that nests must be checked there (the host can't show it).
- The build fails if C stack room drops under 1 KB (now 1,199 bytes).

## Open checks (need a person at the emulator / real X16)

- [ ] BGPLAY by ear (2026-12-21): `bgplay [t120 o4 l4 c c g g a a g2]`
      then draw something; repeated notes heard separately; INSTRUMENT
      changes it; QUIET and STOP silence it; PLAY and BGPLAY together.

- [x] The editor at the keyboard (`make run`): `edit "anything`, typing,
      arrows, Home/End, PgUp/PgDn, Backspace/Del, F2 saves, F10/Esc/STOP
      quit, F1 shows its message, which goes after 3 seconds (also a
      mistake's message after F2); the turtle picture and console text
      come back after. Confirmed by Tim 2026-12-18.
- [x] History at the prompt; the editor's function keys and message
      timeout. Confirmed by Tim 2026-12-11.
- [x] Editor cut/copy/paste (`make run`): F4 a line, F4 again for the
      next, move, F8; F6 twice and F8. Confirmed by Tim 2026-12-18
      (old keys; now F3 cut, F4 copy, F5 paste).
- [x] Editor keys in number order (2026-12-18): F1 Help, F2 Save, F3
      Cut, F4 Copy, F5 Paste, F6 Find, F7 Format, F8 Load, F10 Quit.
      Check the status line and that F3/F4/F5 cut, copy and paste. Confirmed by Tim 2026-12-18.
- [x] Home/End at the prompt and in the editor, Ctrl+A/Ctrl+E, Delete
      at the prompt. Confirmed by Tim 2026-12-11, once his Karabiner
      Home/End rule left x16emu out (docs/external/).

- [x] FM by ear (`make run`): `play [t120 o4 l8 c d e f g2]`,
      `instrument 64 play [o5 l4 a]`, and the STOP key during a long
      `play [t60 l1 c d e f]`. Confirmed by Tim 2026-12-11.

- [x] Line editor at the prompt (`make run`): keyboard confirmed working
      2026-12-08 (after the REPL moved to bank 7).
- [x] Turtle sprite colours (emulator GIF screenshots quantise colours;
      shapes in them are exact). Fine: Tim, 2026-12-18.
- [x] Is the 16×16 rainbow turtle readable? Yes (Tim, 2026-12-18). He
      may touch up the shape in a graphics program (low priority). The
      shape is generated, not drawn: tools/make_sprites.py renders
      make_logo.py's geometry in 36 headings, so a hand-edited shape
      needs the script to read a drawn image (heading 0, maybe a few
      more) and rotate it, keeping the palette indexes.
- [ ] LOGO.PRG + LOGO.BNK on real hardware (SD card), 512 KB and 2 MB.
- [x] Keys at the keyboard (`make run`): `repeat 5 [show ascii readchar]`
      shows each key at once without Return (arrows 145 17 157 29);
      `forever [if keyp [show readchar]]` shows keys as typed. Confirmed
      by Tim 2026-12-09.
- [x] STOP key (`make run`): `forever [make "x 1]`, then Ctrl+C (or
      Pause/Break) prints `Stopping...` and returns to the prompt.
      Confirmed by Tim 2026-12-09.
- [x] `MORE` at the keyboard: `more print primitives`, Space, Return,
      STOP. Confirmed by Tim 2026-12-11.
- [ ] `DIR`, `FILES`, `DIRS` on a real SD card, with a pattern and a
      folder: does CMDR-DOS on the card list as x16emu's host folder does?
- [ ] Six files open at once on a real SD card (after Step 7, with the
      editor): `repeat 6 [openwrite word "f repcount]`, write to each,
      read them back; does CMDR-DOS hold them all?
- [ ] F7 Format on the X16: the result, and how long a long procedure takes (2026-12-20)
- [ ] F9 Save As on the X16; FULLSCREEN staying until a key at the prompt (2026-12-20)
- [ ] F8 in the editor on the X16: the file chooser's screen, arrows, typing, folders and ../ (2026-12-20)
- [ ] F6 Find in the editor on the X16: the bar, Return/Up/Down, Esc, F6 again (2026-12-20)
- [ ] Library autoload from a real SD card: does `LOGOLIB/NAME.LG` open
      (tested with x16emu's host filesystem only), and how long does a
      load take (instant in the emulator)?
- [ ] File positions on a real SD card: copy tests/filepos.lg to the
      card as TEST.LG next to the test build (build/x16test), or type
      parts of it. Passed 2026-12-20 with the ROM's own DOS on an SD
      card image in x16emu; needs ROM R48 or later (P and T commands).

Guide checks (the host build that checks the guide is silent, shows no
prompts and has no real keys or mouse; added 2026-12-20):
- [ ] Chapter 7 (sound) by ear: the tunes (Twinkle, Twinkle; Frère
      Jacques), the instrument numbers in its table, and which
      instrument PLAY uses before any INSTRUMENT (the chapter always
      sets one, as this wasn't confirmed).
- [ ] Chapter 9's random music and chapter 11's bouncing beep (BGTONE).
- [ ] Chapter 11: do the moving turtles (spaceship, bouncing, cat and
      mouse) look smooth at real speed?
- [ ] Chapter 19's examples that are shown but not run: the keyboard
      drawing program, steering with KEYP and WHEN [key], and following
      the mouse.
- [ ] Chapter 25: STEP shows each line on a line of its own, then waits
      for Return (the guide's text assumes so).
- [ ] Chapter 26: after an error with `make "erract [pause]`, is the
      prompt the procedure's name (`oops? `), as for PAUSE?
- [ ] Part 5's moving examples, which the pictures can't show: chapter
      40's colour cycling (rings, waterfall) and fades; chapter 41's
      spinner and rubber band (mouse); chapter 43's flapping bird;
      chapter 45's spinning cube (a few frames a second?); chapter 46's
      ball with BGTONE bounces and the WHEN scene.
- [ ] Part 5's pictures against the X16 itself: sprites and tiles are
      drawn by the host's own code for the pictures (hal_host.c), so
      check chapter 43's shapes and chapter 44's level look the same
      on the X16, and that 640x480 dithering (chapter 39) matches.
- [ ] Chapter 42's Mandelbrot: how long it really takes on the X16, so
      the chapter can say.

## Step 5 — words, lists, arrays, property lists, Logo library

Already built: `FIRST BUTFIRST/BF LAST BUTLAST/BL FPUT LPUT LIST SENTENCE/SE
WORD COUNT ITEM EMPTYP WORDP LISTP NUMBERP EQUALP` (and `?` forms), `MAKE
THING LOCAL NAMEP RUN IF IFELSE REPEAT REPCOUNT STOP OUTPUT`, arithmetic.

Code-size note (2026-12-09): bank 1 (reader/parser) 6.5 KB, bank 2
(arithmetic) 6.0, bank 3 (data/logic/misc/plists) 7.6, bank 4 (turtle)
6.4, bank 6 (arrays, printer) 6.2, bank 7 (REPL, number text) 5.5,
bank 8 (loops, templates) 4.8. LOGO.PRG 31.1 KB; C stack room 4.5 KB.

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
- [x] **5d Logo library**, in three commits (plus loops):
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
  - [x] **5d-2 Loading library files** (2026-12-09): autoload of
        `LOGOLIB/X.LG`, buried library procedures (see "Resume here").
  - [x] **Loops as C primitives** (2026-12-09): `FOR FOREACH WHILE UNTIL
        DO.WHILE DO.UNTIL`, see "Resume here".
  - [x] **5d-3 The library** (2026-12-09), see "Resume here".
- [x] **5e Wrap-up** (2026-12-09): README status and command
      reference (checked against the primitive table), PLAN Step 5 entry
      with the benchmark table and size report.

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

## Fixed: recursion on the 6502 stack (2026-12-08/09)

Recursive C pushes a return address and saved zero-page registers on the
256-byte 6502 hardware stack (the parser: 11-16 bytes per nesting level),
so `EQUALP` on 40-deep lists and ~16 nested brackets crashed the X16
(host builds were fine). `EQUALP`, `SETITEM`'s loop check, the parser,
reader and printer now keep pending work on the evaluator stack.
`tests/cstack.lg` checks deep cases; emulator runs report and limit both
stacks. Still recursive but bounded: `MDARRAY` (20 dimensions, 174 bytes
measured), `intern` (2 levels). Write new code without recursion.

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
- **Printing depth:** ours prints `...` below 100 levels (UCBLogo: no
  limit); UCBLogo shortens deep values inside error messages.
- ~~**Error messages**~~ *done in 7e (2026-12-11):* operators named as
  written, the line under `in proc`, `||` for the empty word. Left:
  UCBLogo's "I don't know how  to" (two spaces, a typo we don't copy).
- **A `TO` line with bad inputs:** UCBLogo reports it at once and runs the
  body lines as instructions; ours reads the whole definition first and
  then reports the error (safer at the keyboard).
- **`(? 2)` / `(?REST 2)` forms** are not supported (`?2` works; `?REST`
  is the rest of the first data input).
- **Named-slot formals:** UCBLogo doesn't accept `[[:x] ...]`; ours
  strips the colon.
- **Deliberate:** arrays have at most 59049 members (UCBLogo: memory
  only); numbers are 32-bit floats (6 significant digits, UCBLogo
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

- *A release version of the project (Tim, 2026-12-30).* A copy for
  users with the working notes taken out: dates of decisions, "Tim:"
  attributions, quoted conversation, the resume-here log and history
  (NEXT.md, the guides' PLAN.md files, the dated parts of PLAN.md and
  FORTH.md). The guides, references, PORTING.md, MODULES.md,
  THIRD_PARTY.md, the examples and the code's comments stay, the
  comments checked for the same things. To decide when it comes up:
  a script that builds the release tree, or a hand-edited branch.

- *Ideas for later (Tim, 2026-12-24): for the game-making guide (part
  7) or the Forth implementation (PLAN §11).* Using VERA's two layers
  for foreground/background or parallax. Today layer 0 is the turtle's
  bitmap (320x240 at 256 colours, 76.8 KB; 640x480 at 4 colours, also
  76.8 KB), layer 1 the text and tiles (tiles over the drawing are
  already a foreground), the turtles sprites between them. Limits: 128
  KB of video memory (two 256-colour 320x240 bitmaps don't fit, two
  16-colour ones of 38.4 KB do; in 640x480 no second bitmap); VERA's
  scroll registers move only tile layers, not bitmaps; the text needs a
  layer. Options, cheapest first:
  1. SETTILESCROLL (a name to agree): hardware-scroll layer 1's tiles
     over the still drawing, in FULLSCREEN only (the text shares the
     layer). Two-level parallax with what VERA has; suggested for a
     C64-style demo.
  2. A mode with two 16-colour drawing layers in 320x240 (a turtle
     draws on the back or the front); text elsewhere. Large.
  3. A scrolling tile background on layer 0 instead of the bitmap: a
     console-style game mode, away from turtle graphics. Large.
- *Not a bug (2026-12-19, re-examined 2026-12-20):* `pu setxy 0 -120 pd
  setxy 0 119` drawing 2 pixels. The screen's rows run from y = -119 to
  120 (py: y 0 is row 120, the row below the middle, as x 0 is the
  column right of it), so y = -120 is one row off the bottom and WRAP
  puts the turtle at y = 120 first. 640x480: -239 to 240. Chapter 39
  gives these ranges. One real oddity left: FILLED with a corner on
  y = -120 in WRAP mode leaves an unfilled sliver at the edge; keep
  shapes on the screen.
- *Planned (Tim, 2026-12-19):* a new default palette. Colours 0-15 are
  the X16's VERA defaults, which copy the C64's VIC-II colours (Tim never
  liked them). When it changes: the colour names in
  docs/guide/06-colour.md's table, the README, tests whose screen
  checksums depend on colours, and the guide's pictures
  (`tools/check_guide.py --write`; `make test` reports them as stale).
- *Done 2026-12-17:* TOWARDS (with turtle numbers) and DISTANCE
  (prims/aim.c, bank 17).
- *Done 2026-12-18:* `LEAD n speed` (lib/LOGOLIB/LEAD.LG,
  tests/lead.lg): the heading for a shot at SPEED (relative to the
  shooter, as duel's torpedoes) to meet turtle n on its present
  velocity; TOWARDS n when it can't be caught. examples/check/duel.lg
  uses TOWARDS and DISTANCE now.
- *Done 2026-12-18:* SORT, MAP, MAP.SE, FILTER, FIND, REDUCE in C.

Speed (keep the 20% bar for risky changes, tests first):
- `FOR` overhead ~0.85 ms per round (general number maths in loop_step):
  a small-integer fast path; `WHILE` re-evaluates its condition list.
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

Compatibility:
- **Compare error messages across the language (Tim, 2026-12-15).** 7e
  matched the wording; this is about *which* error is reported first.
  Found by chance: `print :my-var` (Tim trying a dashed name from
  *Symbolic Computing*, maybe pseudocode) gives UCBLogo "my has no
  value" but ours "I don't know how to var": both read `:my - var`, but
  we check the procedure name before evaluating the variable. Sweep the
  primitives and common mistakes with `make ucb-compare`, list the
  differences, and decide which to match.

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
