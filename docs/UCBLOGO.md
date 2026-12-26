# UCBLogo as the reference interpreter

X16 Logo follows the Berkeley Logo (UCBLogo) dialect. A local UCBLogo is
used to check behaviour: `tools/ucb_compare.sh` runs test files through
both interpreters and shows where they differ. UCBLogo is GPL-3; it is
run as a reference only and none of its code is copied into this project
(PLAN §10). Reading its source to understand a
behaviour is fine.

## Build (macOS, terminal only)

Source: <https://github.com/jrincayc/ucblogo-code>, tag `version_6.2.5`
(commit a021543). No graphics, no wxWidgets, no docs. `configure` needs
the autoconf-archive macros (`AX_CFLAGS_WARN_ALL`, `AX_CHECK_COMPILE_FLAG`)
as well as autoconf and automake:

    brew install autoconf automake autoconf-archive
    git clone https://github.com/jrincayc/ucblogo-code.git ~/opt/src/ucblogo
    cd ~/opt/src/ucblogo && git checkout version_6.2.5
    autoreconf --install
    ./configure --prefix=$HOME/opt/ucblogo --disable-wx --disable-x11 --disable-docs
    make && make install

Its own unit tests (`load "UnitTests.lg` then `RunAll` in `tests/`): 57
pass; the 29 object-system tests fail because it was built without
`--enable-objects`.

Set `UCBLOGO := $(HOME)/opt/ucblogo/bin/ucblogo` in `config.local.mk`,
or pass `UCBLOGO=...` to the tool:

    make host
    UCBLOGO=~/opt/ucblogo/bin/ucblogo tools/ucb_compare.sh build/host/logo [tests/x.lg ...]

Without file names it compares every test that doesn't draw (the
graphics-free build crashes on turtle commands). `evalstack.lg` times out
in UCBLogo (it recurses until X16 Logo's stack overflows).

## Findings (2026-12-08)

`STOP` / `OUTPUT` in 6.2.5, measured with probe programs:

| Where | UCBLogo 6.2.5 |
|---|---|
| `STOP` in `RUN`, `IF` | ends the procedure |
| `STOP` in `REPEAT` (not last instruction) | ends this round only, like *continue* (the manual says it ends the procedure; the code has done this since the 2007 import) |
| `OUTPUT` in `REPEAT` | outputs from the procedure |
| `STOP` in any template (`APPLY`, `FOREACH`) | ends that template call only |
| `OUTPUT` in a `?` or lambda template, `APPLY` used as a command | outputs from the procedure that called `APPLY` |
| `OUTPUT` in a `?` or lambda template whose value is needed | error: `apply didn't output to print` |
| `OUTPUT` in a procedure-text template | the template's output |
| `FOREACH` | a `.MACRO` (the manual calls it a library procedure) |

### Decisions (2026-12-08)

1. **Templates match UCBLogo:** `OUTPUT` in a `?` or lambda template
   outputs from the procedure that ran `APPLY`; if `APPLY`'s value was
   wanted, the template ends without a value (`apply didn't output to
   ...`). `STOP` ends the template only. Procedure-text templates are
   their own procedure.
2. **`STOP` inside `REPEAT` ends the procedure**, as UCBLogo's manual,
   LCSI/Terrapin/MIT Logo and the classic books have it; a deliberate
   departure from 6.2.5's "skip to the next round".
3. **`FOR FOREACH WHILE UNTIL DO.WHILE DO.UNTIL` are C primitives** with
   UCBLogo's behaviour (`STOP` in `FOREACH`'s template skips to the next
   item, `OUTPUT` outputs from the procedure), for speed. Done
   2026-12-09; `tests/loops.lg` matches 6.2.5 except error wording.

Also found and fixed: a procedure whose last instruction called an
operation without using its value (`to a1  b1  end`, `b1` outputs 3)
output that value, because the tail call reused the frame. UCBLogo (and
now X16 Logo) reports `You don't say what to do with 3  in a1`.

### CATCH, THROW, ERROR (2026-12-09)

Probed in 6.2.5 and matched (`tests/catch.lg`):

- Tags compare case-insensitively; numbers work as tags; `(THROW tag
  value)` gives `CATCH` its output, plain `THROW` none.
- `CATCH` used as a command runs its list as statements (a value left
  over is an error inside it); used as an operation, the list's value is
  `CATCH`'s output.
- `OUTPUT` inside `CATCH` outputs from the procedure; if the `CATCH`'s
  own value is wanted, it ends without one (`catch didn't output to
  ...`), as for templates.
- `CATCH "ERROR` catches errors, including parse errors in its list, and
  doesn't output; `ERROR` then outputs `[code message procedure line]`
  once (message a single word), else `[]`. An uncaught error clears it.
- `THROW "ERROR` is error 21 (`Throw "Error`); `(THROW "ERROR msg)` is
  error 35 with msg as the message, located where the throwing procedure
  was called. `THROW "TOPLEVEL` goes back to the prompt silently,
  `THROW "SYSTEM` leaves Logo.
- A `THROW` with no matching `CATCH` reports `Can't find catch tag for
  x` with no location, and `CATCH "ERROR` doesn't catch it.
- Error codes are UCBLogo's (manual, `ERROR`): 2 stack overflow, 4 / 7
  bad input (4 for dividing by zero and `ITEM` past the end), 5 didn't
  output, 6 not enough inputs, 8 too many, 9 / 30 you don't say, 11 no
  value, 13 don't know how, 22 is a primitive, 31 STOP/OUTPUT outside
  a procedure, ...

Differences (deliberate or accepted):

- `STOP` inside `CATCH` ends the procedure (6.2.5 ends just the
  `CATCH`), as decided for `REPEAT`.
- `ERROR`'s 4th member (the instruction line) is always `[]`: X16 Logo
  doesn't keep the source text of running instructions. Likewise error
  messages don't echo the line.
- A procedure called as the last instruction of another (a tail call)
  reuses its caller's frame, so `(THROW "ERROR msg)` there can't name
  the caller.
- Errors from infix operators name the primitive (`quotient doesn't
  like 0`, UCBLogo `/ doesn't like 0`).

### FOREVER, TEST, IFTRUE, IFFALSE (2026-12-09)

Matched (`tests/forever.lg`): `FOREVER` sets `REPCOUNT`; `OUTPUT`
inside it outputs from the procedure; `TEST` is local to the procedure
that runs it and seen by the procedures it calls (a `TEST` at top level
stays in force); `IFTRUE`/`IFT` and `IFFALSE`/`IFF` can output, and
without a `TEST` give error 25 `iftrue without TEST`.
Difference (deliberate): `STOP` inside `FOREVER` ends the procedure, as
for `REPEAT` (6.2.5 leaves just the loop).

### The STOP key (2026-12-09)

UCBLogo 6.2.5 (SIGINT) reports error 16 `Stopping...`, and `CATCH
"ERROR` catches it. X16 Logo gives the same error but doesn't let
`CATCH "ERROR` catch it, following UCBLogo's manual (the interrupt key
acts like `THROW "TOPLEVEL`): otherwise `forever [catch "error
[step]]` could never be stopped.

### Maths (2026-12-09)

`SIN COS ARCTAN RADSIN RADCOS RADARCTAN EXP LN LOG10 POWER FORM` follow
UCBLogo (`tests/maths.lg`, compared to 4 decimal places: X16 Logo's
floats are single precision, about 7 digits, UCBLogo's double).
`(ARCTAN x y)` is the angle of the point (x, y), -180 to 180. `FORM`
rounds exact halves to even, as UCBLogo (printf) does. Differences:
- `LN 0`, `LN -1`, `LOG10 0`, `EXP 1000`, `POWER -8 1/3` are errors
  (code 4, "... doesn't like ..."); UCBLogo outputs inf or nan words,
  which only fail later ("You don't say what to do with -inf").
- Likewise any float result past the single float's range, about
  3.4e38 (`3e38 * 10`, the literal `1e40`), is an error, code 4,
  "Number too big (about 3.4e38 at most)" (number.c num_from_float,
  2026-12-26); UCBLogo's doubles reach 1e308 and then give inf.
- `SIN 180` and `COS 90` are exactly 0 (UCBLogo: 0 too, after its own
  reduction; `RADSIN 3.14159265` is tiny but not 0 in both).
- `FORM`'s precision is 0 to 9 and width up to 60; a negative precision
  (UCBLogo: the width is a printf format) is an error.

### Sound (2026-12-10)

UCBLogo's only sound primitive is `TONE pitch duration`, undocumented;
its source (`ltone`, graphics.c) truncates both inputs and does nothing
if the pitch is 0 or less, and its Mac version counts the duration in
60ths of a second (CSLS `crypto` uses `tone 440 15`). X16 Logo's `TONE`
does the same and waits until the note ends; a duration of 0 or less
does nothing, and pitches above 24,411 Hz (the PSG's limit) play at
24,411. `WAIT` matches UCBLogo (60ths; `wait 1.5` and `wait -1` are
errors) and can be stopped with the STOP key.

Ours only (UCBLogo has nothing like them): `BGTONE QUIET SOUNDP/SOUND?`
(a background queue on the PSG) and `PLAY INSTRUMENT` (the YM2151
through the X16 ROM, in X16 BASIC's `FMPLAY` notation). The tests
(`sound.lg`, `bgsound.lg`, `fm.lg`) therefore can't be compared with
UCBLogo beyond `TONE`'s error messages.

### Workspace (2026-12-11)

`PO POALL POPS PONS POPLS POT POTS TEXT DEFINE COPYDEF ERASE ERALL
ERPS ERNS ERPLS ERN ERPL PROCEDURES NAMES PLISTS CONTENTS PROCEDUREP
PRIMITIVEP DEFINEDP` follow UCBLogo (`tests/workspace.lg`): lists
sorted by name, buried (library) procedures left out, `PO` printing
procedures as typed (comments, `~` line breaks) and variables and
properties as `Make "v 3` / `Pprop "pl "k 7`, a procedure made by
`DEFINE` or `COPYDEF` rebuilt from its tokens with the new name.
Differences:
- `TEXT` shows `(list ...)` as `( list ... )`: our reader splits
  parentheses into words when it reads a line (UCBLogo keeps `(list`
  until the line is run). `PO` shows the text as typed.
- A default input count equal to the number of required inputs
  (`to f :a [:b 2] 1`) isn't kept: `TEXT` and a rebuilt title leave it
  out (same meaning).
- `ERASE` of a program's own version of a primitive that UCBLogo keeps
  in its library (`ABS`, `FOR`, ... see listing.c) brings our primitive
  back; UCBLogo then says "I don't know how to abs".
- `PRIMITIVES` lists 260 names (UCBLogo 6.2.5: 333; it has more
  primitives, and counts some that are library procedures here, such as
  `MAP` and `EDIT`). Both include the operators (`+ - * / = < > <= >=
  <>`), and `PRIMITIVEP "+` is TRUE.
- No `FULLTEXT`.
- `SAVE` writes the same file as UCBLogo (checked byte for byte).
  `LOAD` is a library procedure (`lib/LOGOLIB/LOAD.LG`) over the
  primitive `.LOAD`, which defines a file's procedures as it reads and
  hands back its other instructions, run once the file is closed (so
  loading never runs Logo code while reading). So a file's procedures
  are all defined before any of its instructions run (UCBLogo: in file
  order), and errors say `in load` ("I can't open file x.lg  in load").
  The instructions run one at a time, each parsed after the one before
  has run, so a file can LOAD another and then call its procedures, as
  in UCBLogo.
- `LOAD` says `x defined` for each procedure and `SAVE` says `x saved`
  (Tim, 2026-12-11; UCBLogo says nothing); `(LOAD "f "quiet)` and
  `(SAVE "f "quiet)` say nothing, as UCBLogo.

### Error messages (2026-12-11)

As UCBLogo (`tests/errmsgs.lg`): a primitive written as an operator is
named that way (`/ doesn't like 0 as input`), the empty word shows as
`||`, an error inside a procedure prints the line it happened on under
the message (`[print :x / 0]`) and `ERROR` outputs that line as its
fourth item, and "I don't know how to x" found while preparing a body
says `in` which procedure. Differences: UCBLogo's "I don't know how  to"
has two spaces (we print one); an instruction split over lines with
`~` shows as one line (UCBLogo shows the first physical line); a
call left without an input at the end of a line is "not enough inputs
to +" (UCBLogo reads further and complains about the `+`).

**Sweep, 2026-12-18** (every shared primitive with words, lists, the
empty word, -1, 1.5 and arrays as inputs, too few and too many inputs;
~150 common mistakes; each case run alone in both; tests/errcompat.lg).
Matched: the empty word is `||` in every message, inside lists too
("|| has no value"); an operator is named as written ("not enough
inputs to +"); FPUT and LPUT onto words (`lput 1 "ab` is `ab1`);
`(RANDOM start end)`; SENTENCE refuses arrays; NAMEP refuses lists;
PROCEDUREP and BURIEDP of a number are FALSE; APPLY (and the templates
of FOREACH, MAP, SORT ...) name an unknown procedure or a number first,
"I don't know how to 5"; SETPOS and SETVELOCITY name the whole [x y].
Kept on purpose: single floats print 6 digits; SQRT LN LOG10 of a
negative number are errors (UCBLogo outputs nan); REMAINDER and MODULO
of fractions are errors (UCBLogo truncates), and MODULO -1 -1 is 0
(UCBLogo's -1); CHAR above 255 and FORM's negative widths are errors;
RANDOM names the bad input, not its input list; numbers aren't variable
names (`make 1 2`) or file names (`openwrite 1`); FOR, UNTIL, FOREACH
and the higher-order primitives name themselves where UCBLogo's library
names its helpers. Also matched (Tim, 2026-12-18): more before a `)`
is "too many inputs to" the operator applied last (`(1 + 2 3)`; unary
minus as `-`, UCBLogo's `--`), else "I don't know how to" the first
thing in the parentheses (`(3 4)`); numbers are file and stream names
(`openwrite 7`), and an empty name is "I can't open file ||".

**Unknown procedures are reported when reached (Tim, 2026-12-18),** not
when the line is parsed: `print "hello world` prints hello, then "I
don't know how to world"; `print :my-var` is "my has no value". The
parser makes a call of no inputs to a hidden primitive `{unknown` with
the name (it can't be typed; PRIMITIVES leaves it out), after trying
the library. Defining a new name then bumps defgen if such a call was
made since the last bump (procdef.c), so procedure bodies and RUN lists
parsed before the definition parse again and reach it. PREPARSE no
longer reports unknown names inside bodies; they fail when reached.
A difference left: an error in an optional input's default says "in"
the procedure (UCBLogo doesn't).

**List conditions (2026-12-18, Tim):** as UCBLogo, IF IFELSE TEST AND
OR NOT run a list input as an expression, and AND and OR stop at the
first input that decides, words included (`and "false "x` is FALSE,
not an error). prims/cond.c (bank 18); tests/conditions.lg gives
UCBLogo's output. AND OR NOT TEST share IF's control code, so a plain
`and :a :b` now costs a bank switch: a loop of AND, NOT and IF ran 7%
slower on the X16 (2.09 -> 2.24 s for 1,000 rounds).

### EDIT (2026-12-11)

`EDIT ED EDALL EDPS EDNS EDPLS EDN EDPL` work as UCBLogo's: the text is
what `PO` prints (a new procedure starts as `to name` / `end`), and on
leaving it is read back as by `LOAD`. UCBLogo hands the text to an
external editor; ours is built in (80x60, F2 saves; F10, Esc or STOP
quit without saving; F1 help on the word at the cursor, F6 find, F7
format, F8 put a file in, F9 save as). A
mistake found reading the text back (an unclosed `[`) puts you back in
the editor with the message on its status line. `(EDIT)` with no input
edits the same names again (UCBLogo: the same text). Errors say `in
edit` (the commands are library procedures, as `LOAD`). The text has
to fit in 32 KB (and the clipboard, F3/F4/F5 whole lines, in 8 KB),
and EDIT can't run deep inside a recursion (it borrows the top 5 banks
of the evaluator stack): "Not enough room to edit here".

`EDITALL` (2026-12-23) is a longer name for `EDALL`, as `EDIT` is
for `ED`; UCBLogo has no EDITALL.

`EDITFILE "name` (2026-12-19) edits the file itself in the same editor,
as UCBLogo's: F2 writes the text back to the file, then reads it as
`LOAD` does (procedures defined, other instructions run); F10, Esc or
STOP leave the file untouched. A file that isn't there starts empty.
`(EDIT)` afterwards edits the same file again. The file is written
before it is read back, so a mistake that puts you back in the editor
has already been saved. A bad name says ".edit doesn't like x as input"
(EDITFILE is a library procedure over `.EDIT`).

### Unclosed brackets (2026-12-11)

As UCBLogo (`tests/unclosed.lg`): an `END` line that an unfinished
instruction (an open `(`, `[` or `{`) would swallow is an error, "END
inside multi-line instruction" (with "in name" inside a TO), not part of
the instruction; at the end of the input an open `(` is "')' missing".
Difference: `RUN [print (sum 1 2]` says "')' missing" and goes on
(UCBLogo prints an empty line and stops reading).

### File streams (2026-12-11)

`OPENREAD OPENWRITE OPENAPPEND CLOSE CLOSEALL SETREAD SETWRITE READER
WRITER ALLOPEN EOFP` follow UCBLogo (`tests/streams.lg`): files named by
the word they were opened with, `ALLOPEN` newest first, `READLIST` at
the end of a file outputs the empty word and `READWORD READCHAR
READCHARS` output `[]`, prompts read from the keyboard whatever
`SETREAD` says, error messages go to the screen and `SETWRITE` stays
set after them. Differences:
- `EOFP` reading the keyboard is always false (UCBLogo: whether its
  standard input has ended).
- `SETREAD [a]` (a list other than `[]`) says "setread doesn't like [a]
  as input"; UCBLogo says "File a not open". Both reject lists in
  `OPENREAD`/`OPENWRITE`. Names may hold spaces (`"|my file.txt|`).
- At most 6 files open at once, counting `LOAD`/`SAVE` and the library
  loader (X16 logical files 4-9; our choice, not a KERNAL limit).
  (`DRIBBLE` and `ERASEFILE` came later; see below.)
- File positions (2026-12-20): `OPENUPDATE READPOS SETREADPOS WRITEPOS
  SETWRITEPOS`, as UCBLogo (one position per file, counted in bytes
  from 0; an update file starts at its end). Differences:
  - `OPENUPDATE` makes the file if it isn't there; UCBLogo says "I
    can't open file x".
  - `READPOS`, `WRITEPOS`, `SETREADPOS`, `SETWRITEPOS` with the
    keyboard or the screen say "Not reading from a file" / "Not writing
    to a file"; UCBLogo uses its standard input or output.
  - After `SETREADPOS` at or past the end, `READCHAR` gives `[]` and
    `EOFP` is true; reading past the end can't be undone except by
    another `SETREADPOS`.
  - No `SETWRITEPOS` is needed between reading an update file and
    writing it (UCBLogo asks for one); after reading to the end, writing
    adds to the end (on the X16 the file is opened again first, below).
  - On the X16, CMDR-DOS closes a file once its last byte is read; X16
    Logo opens it again by itself when its position is next asked for or
    set, so this doesn't show (x16/filepos.c). The `P` and `T` drive
    commands need ROM R48 or later.
  - `FILE?` (UCBLogo's other name for `FILEP`) is missing: the library
    file would need a `?` in its name, which FAT doesn't allow, and the
    autoloader's bank had no room to map it.
- `READCHAR`/`READCHARS` from a file give every byte as it is,
  including 13 (CR) and 0: binary files can be read. `READLIST`,
  `READWORD` and the editor take CR, LF or CR LF as the end of a line.

### FILL and LABEL (2026-12-11)

Not compared with UCBLogo (its graphics-free build has no screen); from
the UCBLogo manual. `FILL` fills the pen colour into the turtle's pixel
and every pixel of the same colour joined to it across or up and down
(not diagonally), so a line of any other colour bounds it. Ours does
nothing if the turtle is off the screen or the pixel already has the pen
colour. `LABEL text` writes the text as `PRINT` shows it (a list without
its outer brackets), across the screen whatever the heading, with its
bottom left corner at the turtle, in the pen colour on a transparent
background; the turtle doesn't move. The font is the X16's own 8x8 ISO
font (letters and Latin-1 from 160 up; other characters are blank), so
8 pixels per character; text off the screen is clipped.

### FILLED (2026-12-11)

As UCBLogo's manual and source (graphics.c `lfilled`): the points are
the turtle's start and every place it moves to, pen up or down; the
polygon is filled even-odd (wxWidgets' default, so a five-pointed
star's middle stays empty), then outlined in the pen colour. Ours is a
library procedure (lib/LOGOLIB/FILLED.LG) around the primitives
`.POLYSTART` and `.POLYEND`, so:
- a STOP or OUTPUT in the instructions ends FILLED (in UCBLogo, the
  procedure that called FILLED) and nothing is filled;
- an error in the instructions says "in filled" and shows FILLED's RUN
  line, as errors inside UCBLogo's library procedures do (`MAP` says
  "in map1");
- FILLED inside FILLED is "FILLED can't be used inside FILLED"
  (UCBLogo: "Couldn't initialize graphics");
- the colour is 0-255 (UCBLogo also takes an RGB list);
- at most 1000 moves ("Too many turtle moves for FILLED").
In WRAP mode the points are before wrapping, so a shape that crosses an
edge is one shape, clipped.

### The mouse (2026-12-11)

`MOUSEPOS CLICKPOS BUTTONP BUTTON? BUTTON` as UCBLogo's help: turtle
coordinates; BUTTON outputs the button of the last press since the last
BUTTON (1 left, 2 right, 3 middle) or 0. Ours: the whole screen is the
graphics window (UCBLogo keeps the last position inside its window);
the pointer only appears once a mouse primitive is used; before any
press, CLICKPOS is where the pointer started. Not yet: `BUTTONACT`
(Step 9's event handlers).

### Joysticks (2026-12-11)

Ours; UCBLogo has none. `JOYSTICK n` (0-4) outputs the buttons held as
a list in the order `[up down left right a b x y l r select start]`
(empty if none, or nothing connected); `JOYSTICKP n` / `JOYSTICK? n`
whether one is connected. 0 is the X16 KERNAL's keyboard joystick
(arrows; X or left Ctrl A; Z or left Alt B; S X; A Y; D L; C R; Return
Start; left Shift Select), which counts as connected once a key is
used; 1-4 are the SNES-style controller ports.

### Several turtles (2026-12-16, Step 8c)

Ours; UCBLogo has one turtle. After Atari Logo (1983), whose turtles
are hardware sprites as ours are, but numbered 1-32 (Atari: 0-3).
`TELL n` / `TELL [n ...]` chooses the turtles that turtle commands go
to; a list may repeat a number (`TELL [1 1] FD 10` moves turtle 1
twice, as Atari). `WHO` outputs the number, or the list if TELL was
given a list. A turtle told for the first time appears at home (Atari's
rule); the others start hidden. Each turtle has its own position,
heading, pen (up/down, colour), shown/hidden and shape; WRAP/WINDOW/FENCE, the
screen and FILLED are shared. With several told, a command runs for
each in turn and an operation (XCOR, POS, ...) gives the first one's
value; CLEARSCREEN clears once and homes each; FENCE needs every told
turtle on the screen; a move that fails for one stops there (the
earlier ones have moved). FILL, LABEL and FILLED use the first told
turtle.

`ASK turtles [list]` runs the list with those turtles told, in step
(each instruction for each turtle, then the next), and outputs what the
list outputs, as RUN does: `SETH ASK 2 [HEADING]`. `EACH [list]`: each
told turtle in turn runs the whole list, with WHO giving that turtle
(`EACH [SETH 90 * WHO]`). Both put the told turtles back afterwards,
also after an error, THROW, or STOP/OUTPUT leaving a procedure from
inside the list. ASK doesn't show a turtle it hasn't been TELLed.
Shapes (as Atari Logo): `SETSH n` gives the told turtles shape n
(SHAPE outputs the current one). 0 or the word TURTLE is the turtle and
the word TRIANGLE the classic Logo triangle; both turn with the heading
(the triangle every 20 degrees). Shapes 1-32 (Atari: 1-15) start blank
and don't turn: `PUTSH n rows` sets one from 16 rows of 16 colour
numbers (0-255, the pen colours; 0 transparent), checked in full
before any is written; `GETSH n` outputs them. Atari's PUTSH/GETSH use
16 numbers of 8 bits each instead; the library's `ATARI.SHAPE numbers
(colour)` turns those into rows, each bit two pixels wide. Not yet:
Atari's shape editor EDSH, other sprite sizes. Step 9: SETSP/SPEED,
WHEN, TOUCHING, OVER.

### Drawing without a turtle (2026-12-16)

Ours; UCBLogo has none. In screen pixels: (0, 0) is the top left, x
0-319 to the right, y 0-239 downwards (0-639 and 0-479 in the 640x480
mode; Tim's choice: suits games and tiles). `LINE x1 y1 x2 y2 (colour)`
draws the same pixels a turtle would; `SETPIXEL x y (colour)`; `PIXEL
x y` outputs the colour there, or -1 off the screen; `FILLAT x y
(colour)` fills from that pixel as FILL does from the turtle. The
colour defaults to the first told turtle's pen colour. Positions are
rounded to whole pixels and limited to +-8191; drawing off the screen
just isn't seen. No turtle moves, WRAP/WINDOW/FENCE don't apply, and
FILLED doesn't record them. MSWLogo/FMSLogo have SETPIXEL and PIXEL
too, but for the pixel under the turtle (with an [r g b] colour), not
at x y.

### The 640x480 mode (2026-12-16, Step 8d)

Ours; UCBLogo's screen is whatever window it has. `SETRES 640` (or
`HIRES`) gives 640x480 with four colours; `SETRES 320` (or `LORES`)
the usual 320x240 with 256. Either clears the screen and sends every
turtle home at heading 0 (pens, shapes and shown/hidden stay). In
640x480 a turtle step is one pixel, so the field is +-320 x +-240, and
the text under the graphics is 80 columns; turtles show at half size
(VERA scales sprites with the screen). The four colours start as
black, white, dark red and cyan (pen colours 0-3); `SETHIRESCOLORS [c1
c2 c3 c4]` picks any four of the 256 (they are copied into palette
entries 240-243, put back by LORES). Pen colours 240-243 are the four
themselves, and PIXEL reports a pixel as one of 240-243. Any other pen
colour is drawn as a 4x4 ordered (Bayer) pattern of the two nearest of
the four, or with `SETDITHER "false` as the nearest one. FILL and
FILLAT fill with the pattern, even when it holds the colour filled
over; a patterned area can't be refilled as a whole afterwards (its
pixels of one colour aren't joined), as on 8-bit machines; likewise a
line drawn in a dithered colour has gaps a FILL passes through. The
original plan's name SETSCREENMODE became SETRES (Tim's choice, with
HIRES/LORES); UCBLogo's SETPALETTE n [r g b] (one palette entry) is a
different thing, so ours is SETHIRESCOLORS. `RES` (2026-12-23) outputs
the width SETRES was given, 320 or 640, so `SETRES RES` keeps the mode.

### SETSPLIT and LASTERROR (2026-12-24)

Ours. `SETSPLIT rows` sets how many rows of text SPLITSCREEN keeps
(1-29, 5 at the start, doubled in 640x480); UCBLogo's strip is fixed.
`LASTERROR` prints the last error message the prompt printed, and its
line, again: in the strip a long message scrolls away. UCBLogo's
ERROR outputs only a caught error, so ours is a separate command;
caught errors aren't kept (Tim).

### FULLSCREEN at the prompt (2026-12-20)

UCBLogo switches from FULLSCREEN to SPLITSCREEN whenever it prints,
the prompt included, so FULLSCREEN typed at the prompt flips straight
back. Ours keeps the picture whole while the prompt waits (anything
printed meanwhile goes into the hidden strip) and brings the strip back
at the first key typed (Tim).

### The text window and BURIED (2026-12-16)

`CLEARTEXT`/`CT`, `CURSOR`, `SETCURSOR [column row]` as UCBLogo:
positions from the top left of the text window, which here is the
whole text screen (TEXTSCREEN, 40x30) or the strip under the graphics
(SPLITSCREEN and FULLSCREEN, 40x5); 80x60 and 80x10 in the 640x480
mode. SETCURSOR outside the window, or with anything but two whole
numbers, is "setcursor doesn't like [...] as input" (as UCBLogo, which
also names the list). Turning a split on moves the cursor to the
strip's bottom row, so CURSOR there is [0 4] after a newline. The host
build keeps the same cursor without a screen, so tests agree.

`BURIED` outputs a contents list of what is buried, as UCBLogo. Ours
buries a name for all three kinds at once (BURY "v buries a procedure,
variable and property list called v; UCBLogo's BURY takes a contents
list to say which), so BURIED lists a buried name in each part where it
has something. Library procedures are buried when autoloaded, so they
show (`[[foo lib.collect map] ...]`); UCBLogo's own system variables
(`caseignoredp`, `logoversion` ...) don't exist here.

### Disk listings (2026-12-11)

`DIR FILES DIRS` are ours (UCBLogo has none; MSWLogo has DIR and
FILES): files or folders, sorted by name, with an optional pattern in
parentheses because the input is optional, as for `(ARCTAN x y)`.

Other differences found by `ucb_compare.sh` are listed in NEXT.md.

### PREPARSE and redefinition (Step 9, 2026-12-16)

`PREPARSE name` or `PREPARSE [names]` (an extra; UCBLogo has nothing
like it) parses procedures now instead of on their first call, so a
game can pay for parsing before play starts: `preparse procedures` at
the end of a game's file parses all of it. Measured in x16emu, parsing
costs about 22,000 instructions a line: a 10-line procedure's first
call took 259,600 instructions, later ones 42,400. Errors are PO's for
a primitive or an unknown name, and an error in a body is reported at
once ("not enough inputs to sum in broken").

Parsed procedures now stay parsed when another procedure is defined:
a new procedure, or a new body taking its inputs the same way (same
number, optional and rest inputs, default count), leaves every other
procedure's parsed form alone. Anything that could change how calls
parse still makes them all parse again on their next call: a different
number of inputs, replacing a primitive, ERASE, COPYDEF, or a new
procedure named with `?` or `#` (template slots). Our TO also redefines
an existing procedure, as before; UCBLogo's TO refuses ("f is already
defined").

### Turtles that move by themselves (Step 9, 2026-12-16)

Extras (UCBLogo has no moving turtles; Atari Logo's `SETSP` inspired
them, with units and details of our own, chosen with Tim):

- `SETSPEED n` / `SETSP n`: `n` turtle steps a second along the heading,
  negative backwards; turning (RT, LT, SETH, HOME, CS) turns the motion.
  `SPEED` outputs `n`, or after `SETVELOCITY` the velocity's length; 0
  when not moving. (Atari's documented range is 0-199 with no stated
  unit; ours is steps a second, up to 7,620.)
- `SETVELOCITY [x y]`: steps a second right and up, whatever the
  heading (turning only turns the picture). `VELOCITY` outputs `[x y]`.
- `SETTRAIL "lines` or `SETTRAIL [dots n]`: what a moving turtle with
  its pen down leaves. Lines are drawn between the program's
  instructions and during WAIT, from where the trail was last drawn;
  dots are timed by the interrupt, one every `n` frames, so their
  spacing shows the speed (up to 32 wait to be drawn; more are dropped
  while the program is busy, leaving a gap).
- Edges: WRAP moves a moving turtle across (its trail line goes on
  across the edge), FENCE stops it where it was (SPEED becomes 0), WINDOW
  lets it go to the coordinate limit (±8191) and stops it there.
- Positions move in the 60 Hz interrupt (x16/motion.s), exactly as
  fix16 turtle positions; POS and XCOR report where a turtle is now.
  SETRES stops every turtle. In the test builds (and on the host)
  turtles move only during WAIT, so tests don't depend on timing.

### WHEN handlers and TIMER (Step 9d, 2026-12-16)

Extras (Atari Logo had numbered event "demons"; ours name the condition
as a list, chosen with Tim):

- `WHEN [condition] [instructions]`; the same condition again replaces
  its handler, `WHEN [condition] []` removes it, `CLEARWHENS` removes
  all, `WHENS` outputs `[[condition instructions] ...]`; up to 16.
- Conditions: `[touching a b]`, `[touching a]` (16x16 sprite boxes;
  hidden turtles don't touch), `[over a colour]` (the pixel under the
  turtle's centre), `[edge a]` (a FENCE or WINDOW's limit stopped moving
  turtle a), `[every n]` (frames), `[click]` (a mouse press), `[key]` (a
  key waiting; not at the prompt, where the keys are the typist's).
- A handler fires as its condition becomes true (once per contact;
  `every`, `click` and `key` each time; `key` fires once for every key
waiting, so the handler must READCHAR it) and runs as a procedure of
no inputs:
  `STOP` ends it, an error is reported "in WHEN [condition]" and stops
  the program, and the handler stays (Tim: a live system). The STOP
  key removes every handler and stops every turtle moving by itself,
  in a program or at the prompt (Tim, 2026-12-17). Handlers run one at
  a time, taking turns (after one runs, the next is looked for after
  it in the table, so one always due can't starve the others), between instructions,
  during `WAIT` (each frame), and at the prompt, where the line being
  typed is kept and shown again after the handler's output. After one
  returns, the program runs an instruction before the next may start,
  so a handler slower than its own `[every n]` slows the program but
  can't stop it.
- `WAIT n` now ends n frames after it started, however long handlers
  run during it.
- `TIMER`: seconds since start-up or `RESETTIMER` (`RESETT`), with 1/60
  fractions (Scratch's and NetLogo's unit; MicroWorlds' TIMER counts
  tenths).

### Tiles (Step 9e, 2026-12-16)

Extras: tiles on the text layer (Tim's option A; a 16-colour tile layer
in place of the bitmap is planned as an advanced option).

- `DEFTILE n rows`: tile n (1-32) as 8 rows, each a number 0-255 (bit 7
  the left pixel) or a word of 8 characters ("." or space empty).
  Tiles are character codes 128-159 of the text layer's font, which the
  ISO font doesn't print.
- `SETTILE [col row] n`, `(SETTILE [col row] n fg bg)`: colours 0-15,
  0 transparent (default white on transparent); n 0 empties the cell.
  The grid is the cells above the text strip, 40 x 25, from the top
  left. `TILE [col row]` outputs the tile there; `CLEARTILES`.
- `WHEN [ontile a n]`: turtle a's centre enters a cell holding tile n.
- A copy of the grid is kept (RAM bank 5), so tiles come back after
  TEXTSCREEN and after the 640x480 mode, where they aren't shown (SETTILE
  there stores them for LORES). FULLSCREEN now keeps the text layer on,
  with the strip's text invisible, so tiles stay visible.

### TOWARDS and DISTANCE (2026-12-17)

`TOWARDS [x y]` as UCBLogo (the heading to a point, 0 for the turtle's
own place; probed: same results, to our 6 significant digits). Extras
(Tim): `TOWARDS n` to turtle n, moving or not; `DISTANCE [x y]` and
`DISTANCE n` (LCSI's Logos have DISTANCE; UCBLogo doesn't). Both answer
for the first told turtle, as POS does. `LEAD n speed` (library,
2026-12-18; in neither): the heading for a shot to meet moving turtle n.

### RUNRESULT, SORT and the higher-order primitives (2026-12-17/18)

- `RUNRESULT list` as UCBLogo: `[]` if the list outputs nothing, else a
  one-member list; OUTPUT or STOP inside it is error 38, "Can't use
  OUTPUT or STOP inside RUNRESULT" (found by the Step 9 audit: before,
  OUTPUT left the procedure around it).
- `MAP MAP.SE FILTER FIND REDUCE` are primitives (UCBLogo's are library
  procedures), with the same results. Errors name the primitive where
  UCBLogo names its library's helpers: `filter [?] [1 2]` is "filter
  doesn't like 1 as input", UCBLogo's "if doesn't like 1 as input in
  filter"; `map [print ?] [1 2]` is "[print ?] didn't output to map",
  UCBLogo's "apply didn't output to combine in map1".
- FOREACH on an array (2026-12-22): not in UCBLogo, which refuses
  arrays ("bfs doesn't like {1 2 3} as input in foreach1"). The
  members as FOREACH starts (a SETITEM inside it changes the array but
  not the `?`s still to come), `?REST` a list of the rest, and `#` the
  index SETITEM takes: it counts from the first input's origin if that
  is an array, else from 1. MAP, FILTER and the others still refuse
  arrays, as UCBLogo does.
- `SORT list` and `(SORT list test)`: not in UCBLogo. The default order
  is numbers, then words (case ignored, as BEFOREP), then lists, then
  arrays; stable.

### .IMPLIEDSHOW (2026-12-18)

- `.IMPLIEDSHOW "true` is ours (Tim's idea): at the prompt, each value
  the typed line leaves over is shown as SHOW would, so `3 + 4` prints
  7 and `3 4` prints 3 then 4, instead of UCBLogo's "You don't say what
  to do with 7". Only the line typed at the prompt: a procedure's body,
  RUN's list and REPEAT's still give the error. `.IMPLIEDSHOW "false`
  (the start) turns it off.

### CASCADE in C (2026-12-18)

- `CASCADE` is a primitive (prims/cascade.c, code bank 19), as
  UCBLogo's library procedure: a number of rounds (its INT; negative is
  an error) or an end-test template tested before each round with `#`
  the round to come; several template/start pairs, each round applying
  every template to all the values (`?1 ?2 ...`); the final template,
  default `[?1]`. tests/cascade.lg's results are UCBLogo's. A template
  that outputs nothing: "[print ?] didn't output to cascade", as MAP
  says it; UCBLogo names its helpers ("apply didn't output to fput in
  cascade.eval"). About 27 ms a round before, 2.4 ms now.

### Bits, RERANDOM, GC, ARITY; TIMEIT (2026-12-18)

- `BITAND BITOR BITXOR` (any number of inputs; none: -1, 0, 0),
  `BITNOT ASHIFT LSHIFT` as UCBLogo on 32-bit integers; a number with a
  decimal point is refused even when whole, as there. Difference: 6.2.5
  widens some shifts to 64 bits (`ashift 1 31` is 2147483648 there,
  -2147483648 here; shifts of 32 or more give 0 or -1 here).
- `RERANDOM`, `(RERANDOM seed)`: RANDOM's sequence restarts (the same for
  the same seed). Ours starts with the same sequence every run anyway.
- `GC`, `(GC x)`: a collection now (ours always collects everything).
- `ARITY name`: `[min default max]`, -1 for no maximum.
- `ERF` is ERASEFILE's short name, as in UCBLogo. (An error function
  by that name was added here first by mistake and taken out again.)
- `TIMEIT` (library, ours): `(timeit [instructions] times)` runs them as
  the body of one REPEAT and prints the seconds and the time each.
- tests/bits.lg. New commands go in the library where they can: each
  primitive costs 8 bytes of resident RAM (its table entry).

### Pen modes, background and palette (2026-12-18)

- `PENPAINT PENERASE PENREVERSE PENMODE` are per turtle (TELL), as the
  pen colour; `PPT PE PX`, `PEN SETPEN` (UCBLogo's library procedures:
  size always `[1 1]`, pattern `[]`) and `SETBG BG` are in our library.
- The background is palette entry 0: SETBACKGROUND copies the colour
  into it, so the background changes at once and drawings stay (UCBLogo
  repaints its window). Colour 0 is the background, as in Apple and
  Atari Logo: PENERASE draws in colour 0 and CLEARSCREEN clears to it.
  PALETTE 0 is colour 0's own colour (black unless SETPALETTE 0).
- RGB lists are percents, as UCBLogo's, kept in VERA's sixteenths
  (`[100 50 0]` comes back `[100 53 0]`). SETPALETTE takes any colour
  0-255 (UCBLogo: 8 and up).
- PENREVERSE XORs the pen colour's number into each pixel (640x480: the
  pixel's 2-bit value with the colour's pattern). Every reversed line
  (the turtle's, and a moving turtle's trail) leaves out its first
  pixel, which the last line ended on, so a shape keeps its corners;
  drawing the same shape again takes it all away. In UCBLogo the shared
  pixel is XORed twice, so corners vanish. The price: `fd 10 bk 10` in
  reverse leaves the two ends (changed 2026-12-20, guide chapter 41).
- tests/penmode.lg.

### CASE and COND (2026-12-18)

Primitives here (UCBLogo: library macros), with the same effect: the
chosen clause's instructions are RUN in the caller, so `OUTPUT` and
`STOP` in a clause act for the procedure, and COND runs each condition
only when it is reached. CASE compares with MEMBERP, so
`case "b [[abc ...]]` matches as in UCBLogo. Differences, all in
errors (tests/casecond.lg):
- With no clause chosen and the result used: "case didn't output to
  show" here, "Macro returned [] instead of a list" in UCBLogo.
- A clause with two values (`[[1 > 0] 6 7]` used as an input): "You
  don't say what to do with 6" here, "Runlist [6 7] has more than one
  expression" there.
- A clause that is a word: "case doesn't like x as input" (error 7)
  here; UCBLogo gives "I don't know how to x" (35), or for `cond "x`
  nothing at all.
- Empty clauses are checked before anything runs here; UCBLogo finds
  one only when it reaches it.

### PARSE, RUNPARSE, READWORD, READRAWLINE, ERASEFILE (2026-12-18)

- `READWORD` now takes a backslash as making the next character an
  ordinary one (`a\ b` gives `a b`; bars stay), as UCBLogo does; before,
  it kept the line as typed, which is now `READRAWLINE`.
- `PARSE "text`: the list READLIST would give. A bracket still open at
  the end of the text closes there (`parse "|[a b|` is `[[a b]]`, a
  brace an array); UCBLogo makes an unmatched bracket an ordinary
  character (a word `[a`), and `]` with no `[` too, which is an error
  here ("unexpected ']'").
- `RUNPARSE` splits a word's characters at operators even when the word
  was typed with bars (`runparse "|print 3+4|` is `[print 3 + 4]`);
  UCBLogo leaves barred characters alone (`[print 3+4]`).
- `READLIST` (and PARSE) drop a `;` comment; UCBLogo's READLIST keeps
  `;` as a word.
- `ERASEFILE/ERF`: a missing file is no error, as in UCBLogo. (Changed
  2026-12-26: it is an error, "File x isn't there", unless
  `(ERASEFILE "name "quiet)`, which is UCBLogo's ERASEFILE.)

### Reader and evaluator details (core audit, 2026-12-26)

Each case run alone in both:
- `print - :n` (a minus with spaces on both sides, nothing before it)
  is minus :n here; UCBLogo reads it as subtraction with no left input,
  "not enough inputs to print".
- A `~` ending a line is a space where the lines join, so a word can't
  be continued onto the next line: `print "~` then `print "x` prints an
  empty line and x; UCBLogo joins the two into `print "print "x`.
  FIXLINES writes ` ~`, a space first, which reads the same in both.
- `.SETFIRST` and `.SETBF` on a list that has been run: the list then
  runs as it now is; UCBLogo keeps running the list it parsed before.

### The rest of group 1: library procedures, VBARREDP, BURY (2026-12-18)

- Library, as UCBLogo's: FILEP, NAMELIST, PLLIST, PON, POPL, BURYALL,
  UNBURYALL, BURYNAME, UNBURYNAME. PON and POPL report errors as PO's
  (UCBLogo re-throws them as its own).
- `ARC angle radius` (library here; a primitive in UCBLogo): segments of
  about 4 steps, drawn with SETPOS, so a turtle that is shown is seen
  going round; the pen is put back and the turtle returns to the centre.
- `GLOBAL` (library) does nothing: UCBLogo's is for SETXYZ, which this
  Logo doesn't have; in both the name gets no value.
- `VBARREDP VBARRED? BACKSLASHEDP BACKSLASHED?` always output FALSE: the
  reader here doesn't mark characters typed in bars or after a
  backslash. `RAWASCII` is ASCII (ours never translates characters).
- `BURY` and `UNBURY` take a contents list `[procs names plists]`. The
  buried flag belongs to the name, so burying variable `x` buries a
  procedure or property list named `x` too (UCBLogo keeps them apart).

### TRACE, STEP, PAUSE (2026-12-18)

As in UCBLogo, with the same report formats (tests/debug.lg), except:
- Traced and stepped are flags on a name (as BURY's here): tracing
  procedure `x` also traces variable `x` and property list `x`.
- STEP of a variable (UCBLogo reports it being shadowed by a local)
  does nothing here.
- TRACED and STEPPED (library) list only what CONTENTS lists: buried
  names (library procedures) are left out.
- An error typed at a PAUSE prompt names the paused procedure and its
  line ("/ doesn't like 0 as input  in p" then "[pause]"); UCBLogo names
  neither.
- STOP or OUTPUT typed at a PAUSE prompt stops the paused procedure (or
  outputs from it); a CATCH in the paused procedure doesn't catch what
  is typed at the prompt, as in UCBLogo.
- Ctrl+C at a PAUSE prompt (in something typed there) stops that and
  stays in the pause; THROW "TOPLEVEL leaves every pause.
- ERRACT: a list value is run after an uncaught error, in the procedure
  that went wrong, so `[pause]` pauses there. Here the error message is
  printed first, then the list runs; UCBLogo runs the list first and
  prints the message after it. CONTINUE with a value from an ERRACT pause
  doesn't give the failed primitive a value: the error still stops the
  procedure. An error inside the ERRACT list itself is reported and not
  acted on again. A word value (`make "erract "pause`) is ignored, where
  UCBLogo goes wrong.

A fix found on the way: "You don't say what to do with ..." in a
procedure now shows the line under it, as UCBLogo does.

### Settings variables, DRIBBLE, PREFIX, FULLTEXT, SAVEL (2026-12-18)

- LOGOVERSION is 0.3 (this Logo's version; UCBLogo's is 6.2). It and
  CASEIGNOREDP are set at start-up and buried, so BURIED lists them as
  UCBLogo's does (UCBLogo buries a few more: ALLOWGETSET,
  COMMAND.LINE, FULLPRINTP, LOGOPLATFORM, UNBURYONEDIT,
  USEALTERNATENAMES).
- CASEIGNOREDP "FALSE makes EQUALP, =, NOTEQUALP, MEMBERP, MEMBER,
  SUBSTRINGP and BEFOREP (and CASE, which uses MEMBERP) compare letters
  exactly. SORT, property names and procedure and variable names still
  ignore case.
- PRINTDEPTHLIMIT and PRINTWIDTHLIMIT apply to PRINT, TYPE and SHOW
  (and values .IMPLIEDSHOW shows), not to PO, SAVE or error messages.
  A value that isn't a whole number from 0 up is no limit, as in
  UCBLogo. PRINTWIDTHLIMIT 0 is no limit here; UCBLogo also leaves
  lists alone but prints an array as {...}.
- FULLPRINTP "TRUE puts bars round a word containing a space, tab,
  newline or one of + - * / = < > ( ) [ ] { } ; " ~ | : ? and round the
  empty word (||), as UCBLogo does. PO and SAVE now always do this for
  variable values and property lists (Make "x [|a b| || c]), where
  they used to drop the bars. A word read with a backslash (a\ b)
  prints with bars here, with the backslash in UCBLogo.
- A barred word with a parenthesis typed in an instruction ("|a(b|)
  used to give "')' missing"; fixed 2026-12-19 (see Macros).
- REDEFP "TRUE lets TO, DEFINE and COPYDEF replace any primitive.
  ERASE of a replaced primitive brings it back; ERASE can't remove a
  primitive itself.
- DRIBBLE copies the screen's output and each line typed (keyboard
  lines, not lines LOAD reads) into the file; prompts are included
  when Logo shows them. "Already dribbling" is error 17. The dribble
  file isn't a stream, as in UCBLogo: CLOSE and CLOSEALL leave it.
- SETPREFIX applies to every command that takes a file name (OPENREAD,
  OPENWRITE, OPENAPPEND, LOAD, SAVE, SAVEL, ERASEFILE, DRIBBLE, and
  DIR, FILES and DIRS when given a pattern); a trailing / is dropped.
  DIR with no input still lists the top folder. Library autoload is
  never affected.
- FULLTEXT outputs words, one per line as typed, and the word end; for
  a procedure with no text (DEFINE) a list [to name :x ...], TEXT's
  lines and [end], as UCBLogo. After COPYDEF the title is rebuilt as a
  list and the body lines are words. A line over 255 characters is cut
  to 255.
- SAVEL is a library procedure, as in UCBLogo.
- ERRACT is described under TRACE, STEP, PAUSE above.

### Macros (2026-12-19)

`.MACRO`, `.DEFMACRO`, `MACROP`/`MACRO?` and `MACROEXPAND`, compared
with UCBLogo 6.2.5 in tests/macros.lg. The same as UCBLogo: the output
list runs in the caller's place (STOP, OUTPUT and LOCAL act for the
caller); a macro that repeats by calling itself last runs in constant
space; APPLY, MAP and the other templates expand a macro too;
COPYDEF keeps a procedure a macro; PO, POT, SAVE, FULLTEXT and EDIT
show `.macro`; "Macro returned x instead of a list" is error 29 and
"x is not a macro." (MACROEXPAND) 35. Differences:
- "Macro returned ..." is reported where the macro was called, not
  inside the macro (UCBLogo adds "in name" and the macro's line).
- TO and .MACRO may redefine a procedure or a macro directly; UCBLogo
  says "x is already defined" for a macro until it is erased.
- An expansion that STOPs while its value is wanted (`print m`, m
  outputting [stop]) stops the procedure, as `print run [stop]` does
  here; UCBLogo says "stop didn't output to print".
- MACROEXPAND is a primitive (a library procedure in UCBLogo).

Backquote (`` ` ``) is a library procedure, written for this Logo from
the manual's description (UCBLogo's library is GPL): LOGOLIB/BACKQUOTE.LG,
which autoload loads for the name `` ` ``. The manual's examples give the
same results (tests/backquote.lg). Three cases where UCBLogo 6.2.5's
library fails with an error work here as the manual describes: `",:v`
or `:,:v` when v is a list (the first word is used), `",[list ...]`,
and the empty word in the list. With it, CSLS `pascal` (compiling and
running a Pascal program), `plot` and `streams` run as in UCBLogo.

Fixed on the way (tests/compat.lg):
- A word read with bars keeps its characters when run: `"|(|` and
  `"|a(b|` in an instruction used to give "')' missing" (RUNPARSE split
  them). The reader marks the word (WF_BARRED); as the mark is on the
  word itself, the same text built another way is also kept whole
  while the barred one exists (UCBLogo marks each occurrence).
  In a list, a ( or ) straight after the bars ends the word
  (2026-12-20: `[type (word "a "|x y|)]` gave "')' missing" when run,
  which broke TIMEIT), so as data `[a "|x y|)]` has 3 members here and
  2 in UCBLogo.
- FOR's control list took `:n-1` as the variable n-1; it is now
  `:n - 1`, as in UCBLogo.

### TAG and GOTO (2026-12-19)

As UCBLogo (tests/goto.lg): GOTO finds the TAG with the same input
among the procedure's own instructions (not one inside a list such as
IF's), upper and lower case alike; the input may be computed (`goto :w`);
"goto doesn't like x as input" if there is none; "Can only use goto
inside a procedure" at the prompt. Differences:
- GOTO from inside REPEAT, FOR, WHILE, CATCH or a RUN list leaves them,
  as STOP does: REPCOUNT is the caller's REPEAT's again and a FOR
  variable gets its value back. UCBLogo 6.2.5 jumps, then goes back into
  the REPEAT or CATCH when the rest of the body is done (`repeat 3 [goto
  "out]` runs the code after the tag three times).
- GOTO while an input is wanted (`print sum 1 goto "z`) jumps, as STOP
  there stops; UCBLogo gives an error.
- TAG doesn't check that its input is a quoted word.

### SETSCRUNCH and SCRUNCH (2026-12-19)

As UCBLogo, turtles keep their positions in screen units, so programs
see turtle steps (POS, XCOR, TOWARDS, DISTANCE, VELOCITY, SPEED and
MOUSEPOS divide by the factors; FORWARD, SETPOS, SETSPEED and
SETVELOCITY multiply), and changing the factors leaves the turtle where
it is on the screen (its POS changes). WRAP, FENCE, WINDOW and moving
turtles work in screen units unchanged. Differences:
- Each factor must be from 0.01 to 100 (UCBLogo takes any number).
- The factors start at 1 1 and aren't remembered between sessions
  (UCBLogo for DOS keeps them in SCRUNCH.DAT).
- LABEL's text size doesn't follow them (UCBLogo's wxWidgets build
  scales the font).
- PIXEL, SETPIXEL, LINE and FILLAT are in screen pixels, unscrunched.

### SORT and CASEIGNOREDP, CSEQ, STARTUP.LG (2026-12-19)

- SORT (ours) now follows CASEIGNOREDP as BEFOREP does: words in
  character-code order (capitals first) when it is FALSE.
- CSEQ from to (library, ours, after ISEQ): the characters from one to
  the other by code, `cseq "a "e` -> [a b c d e].
- STARTUP.LG next to LOGO.PRG is loaded quietly before the first prompt.
  UCBLogo loads the files named on its command line instead; there is no
  command line on the X16.

### The sound engine's voices (2026-12-23)

Ours (UCBLogo has only TONE): `SETWAVE SETPULSE SETVOLUME SETPAN
SETENVELOPE NOTE NOTEON NOTEOFF VOICEP/VOICE?` play notes in the
background on the PSG's 16 voices, each shaped by its own envelope,
stepped by the 60 Hz interrupt (code bank 22). TONE moved from voice 1
to 16 and BGTONE from 2 to 15, leaving 1-14 for NOTE. `.VOICELEVEL v`
(how loud a voice is now, 0-63) is for tests. Test builds step the
voices only while WAIT or TONE waits, as they move turtles, so a test's
levels agree on the host and the X16.

FM voices (also 2026-12-23): voices 17-24 are the YM2151's 8 channels.
`SETINSTRUMENT v n` gives one a ROM instrument (0-162, as INSTRUMENT),
whose own envelope shapes its notes; SETVOLUME, SETPAN, NOTE, NOTEON,
NOTEOFF and VOICEP work on them too, SETWAVE, SETPULSE, SETENVELOPE and
.VOICELEVEL don't. PLAY moved to the YM2151's last channel (voice 24)
and BGPLAY to the one before it (voice 23), leaving 17-22 for NOTE. An FM pitch is
C#0 to C8 (18 to 4186 Hz).

Wobble (also 2026-12-23): `SETWOBBLE speed` and `(SETWOBBLE speed
wave)` set the YM2151's LFO, which every FM voice shares (0-52 wobbles
a second, whole numbers; `"triangle`, `"saw`, `"square` or `"random`);
`SETVIBRATO voice 0-7` and `SETTREMOLO voice 0-3` say how much an FM
voice's pitch or volume follows it. Only FM voices: VERA's PSG has no
LFO. A voice wobbles only as these say, whatever its instrument.

Songs (also 2026-12-23): `PATTERN "name [tracks]` (a track is a voice
and its steps, a step a quarter beat: a pitch, `-` to hold, `.` for
silence, or `[pitch volume]` for a note with a volume of its own,
0-63, below the voice's), `PLAYSONG [names]`, `LOOPSONG [names]`, `STOPSONG`,
`SONGP/SONG?`, `SETTEMPO bpm`, `MUTE v`, `UNMUTE v`, `NEXTPATTERN`,
`CURRENTPATTERN`, `BEATNUMBER`, `FADE 60ths`, `ERASEPATTERN "name`, `ERASEPATTERNS`
and `WHEN [beat]` play music in the
background from the 60 Hz interrupt (code bank 23; minimum RAM 320 KB, 328 KB since code bank 24, 336 KB since code bank 25).
A PLAYSONG or LOOPSONG while a song plays starts when the pattern
playing ends. At a pattern's end the voices the next one doesn't use
are let go; a voice it uses carries on, so a `-` holds its note across.

The drum kit (also 2026-12-23): a pattern's track `[kit step ...]`
plays drums by name (`kick snare hat openhat crash` and the rest, or
`drum25`-`drum87` for any General MIDI drum), several to a step
(`[kick hat]`, `[snare 30]` with a volume): the X16 ROM's FM drums on
the FM voices the song leaves free. `SETDRUM drum voice pitch` moves a
drum to a voice of its own, `(SETDRUM drum)` back; `MUTE "kit` and
`UNMUTE "kit`. UCBLogo has none of it.

### HELP and F1 (2026-12-24)

UCBLogo's `HELP "name` prints that primitive's page from a folder of
help files (`HELP` alone lists every name). Ours prints its entry from
the language reference (docs/reference, built into
`LOGOLIB/HELP.TXT` and `HELP.IDX` by tools/make_help.py): how to type
it, what it does, and an example whose code fits 40 columns. `HELP`
alone lists the 15 groups, and `HELP 7` one group's names. A procedure
of your own with no entry shows its title line. F1 in the editor shows
the entry for the word at the cursor (the library's `EDIT.F1`). As in
UCBLogo, HELP is a library procedure.

A procedure (not a primitive) with optional inputs may now end a line
without them, as `help` does: `to h [:x 0] 1` then `h` alone uses the
default, while `h 5` still takes an input. Before, our parser asked
for the default count's inputs, as it still does for primitives
(`print` alone is "not enough inputs to print"). Ours: UCBLogo 6.2
says "not enough inputs to h" there.
