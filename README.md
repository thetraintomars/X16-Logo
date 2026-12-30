<p align="center">
  <img src="assets/logo/turtle-64-x8.png" width="256" alt="X16 Logo turtle: a top-down turtle in the rainbow bands of the Commander X16 boot logo">
</p>

# X16 Logo

An educational implementation of the **Logo** programming language for the
[Commander X16](https://www.commanderx16.com/), with turtle graphics on the
VERA video chip, sound on the VERA PSG and YM2151, and the full set of word,
list, variable and procedure primitives (UCBLogo dialect).

<p align="center">
  <img src="assets/screenshots/turtle-square.gif" width="320" alt="The X16 Logo turtle, striped in rainbow colours, drawing a yellow square on a black screen: it walks each side and turns at each corner">
</p>

> **Status:** Steps 1–7 of 9 are done: the interpreter core, turtle
> graphics, the word, list, array and property-list primitives with the
> Logo library (checked against UCBLogo 6.2.5), sound (PSG tones, a
> background queue, FM tunes), and the workspace: a full-screen editor,
> SAVE/LOAD, file streams, command-line history and UCBLogo's error
> messages. The same tests pass on the X16 (emulator, 512 KB and 2 MB) as
> in the host build. Next: extras (Step 8). See [docs/PLAN.md](docs/PLAN.md) for the architecture and
> roadmap, and [docs/UCBLOGO.md](docs/UCBLOGO.md) for where X16 Logo
> differs from UCBLogo.

New to Logo or to programming? Start with the beginner's guide,
[Learning X16 Logo](docs/guide/README.md), and for Forth on the X16
[Learning X16 Forth](docs/forth-guide/README.md); both are also on the
web, as one page each, at <https://thetraintomars.github.io/X16-Logo/>. For every command in short,
with an example, see the [language reference](docs/reference/README.md);
the same text is built in: type `HELP "FD`, `HELP "MAP`, or `HELP` for
the list of groups, or press **F1** in the editor for the word at the
cursor.

## Turtle graphics

<table>
<tr>
<td>

```logo
to square :size
  repeat 4 [fd :size rt 90]
end

cs ht fs
repeat 36 [
  setpc item 1 + remainder repcount 6 [2 8 7 5 14 4]
  square 80
  rt 10
]
```

</td>
<td><img src="assets/screenshots/rotating-squares.png" width="360" alt="36 squares in red, orange, yellow, green, blue and purple, each turned 10 degrees from the last, making a round rosette on a black screen"></td>
</tr>
</table>

The screen is 320×240 with the origin in the middle; positions are
limited to ±8191. Logo starts with the text screen; the first turtle
command splits it (graphics above, five text lines below).

- **Moving and the pen:** `FORWARD/FD BACK/BK LEFT/LT RIGHT/RT HOME SETXY
  SETX SETY SETPOS SETHEADING/SETH`, `XCOR YCOR POS HEADING`,
  `TOWARDS` and `DISTANCE` (to a point `[x y]` or to a turtle number),
  `CLEARSCREEN/CS CLEAN PENUP/PU PENDOWN/PD PENDOWNP`, `SETPENCOLOR/SETPC
  PENCOLOR/PC` (0–255, the VERA palette), `SHOWTURTLE/ST HIDETURTLE/HT
  SHOWNP`, `WRAP WINDOW FENCE`; `SETSCRUNCH xscale yscale` stretches
  turtle steps on the screen (`setscrunch 2 1`: twice as wide; positions,
  TOWARDS and velocities stay in turtle steps), `SCRUNCH` outputs
  `[xscale yscale]`.
- **Pen modes and colours:** `PENPAINT/PPT` (the usual), `PENERASE/PE`
  (draws in the background) and `PENREVERSE/PX` (each pixel XORed with
  the pen colour, so the same shape again takes it away; each line
  leaves out its first pixel, so a shape keeps its corners) put the pen down
  in that mode; `PENMODE` says which; `PEN` and `SETPEN` save and restore
  the pen. `SETBACKGROUND/SETBG colour` (a number or `[r g b]` in
  percent) changes the background at once, drawings kept;
  `BACKGROUND/BG`. `SETPALETTE n [r g b]` changes colour n, `PALETTE n`
  outputs it. Colour 0 is the background: CLEARSCREEN clears to it.
- **Filling and text:** `FILL` fills the area around the turtle in the
  pen colour, up to any line of another colour. `FILLED colour
  [instructions]` runs the instructions, then fills the shape the turtle
  went round in the colour and outlines it in the pen colour. `LABEL
  text` writes the text at the turtle in the pen colour with the X16's
  8×8 font.
- **Several turtles:** up to 32. `TELL 2` or `TELL [1 2 3]` chooses which
  turtles the turtle commands go to, and `WHO` says which. `ASK 2 [FD
  10]` runs a list for other turtles; `EACH [SETH 90 * WHO]` runs it for
  each told turtle in turn. Each turtle has its own position, heading,
  pen, colour and shape.
- **Turtles that move by themselves:** `SETSPEED n` (or `SETSP`) moves
  the told turtles `n` steps a second along their heading until told
  otherwise (negative: backwards; turning turns the motion too).
  `SETVELOCITY [x y]` moves them `x` steps a second to the right and `y`
  up whatever their heading, as a spaceship drifts while it turns.
  `SPEED` and `VELOCITY` report; `SETSPEED 0` stops. They move 60 times
  a second while the program does other things; with the pen down they
  leave a trail: a line (`SETTRAIL "lines`, the default) or a dot every
  `n` frames (`SETTRAIL [dots 6]`), whose spacing shows the speed.
  `WRAP`, `FENCE` (a moving turtle stops at the edge) and `WINDOW` apply.
- **Events:** `WHEN [condition] [instructions]` runs the instructions
  each time the condition becomes true: `[touching 1 2]`, `[touching
  1]` (any other turtle), `[over 1 4]` (turtle 1 over colour 4), `[edge
  1]` (a FENCE stopped it), `[every 30]` (frames), `[click]`, `[key]`.
  They run between instructions, during `WAIT`, and at the prompt too
  (except `[key]`), one at a time, taking turns (a handler that is
  always due can't hold up the others); `STOP` ends one. `WHEN
  [condition] []` removes one, `CLEARWHENS` all, `WHENS` lists them.
  The **STOP** key (Ctrl+C) removes them all too, and stops every
  turtle that moves by itself. `TIMER` gives
  the seconds since start or `RESETTIMER`/`RESETT`.
- **Tiles:** up to 32 tiles of your own, 8×8 pixels, placed in a 40×25
  grid over the drawing: `DEFTILE 1 [..XXXX.. .X....X. ...]` (eight rows
  as pictures, or numbers 0–255), `SETTILE [col row] 1` or `(SETTILE
  [col row] 1 fg bg)` (colours 0–15, 0 transparent; tile 0 empties a
  cell), `TILE [col row]`, `CLEARTILES`, and `WHEN [ontile 1 2] [...]`
  for a turtle entering a tile. They stay through TEXTSCREEN and the
  640×480 mode (where they aren't shown).
- **Shapes:** `SETSH "triangle` gives the classic Logo triangle, `SETSH
  1`–`32` a shape made with `PUTSH n rows` from 16 rows of 16 colours;
  `SHAPE` and `GETSH n` read them back. `ATARI.SHAPE` converts Atari
  Logo shapes.
- **Drawing without a turtle**, in screen pixels with (0, 0) at the top
  left: `LINE x1 y1 x2 y2`, `SETPIXEL x y` and `FILLAT x y`, each with an
  optional colour, and `PIXEL x y`.
- **640×480:** `HIRES` or `SETRES 640` (`LORES` or `SETRES 320` goes
  back; `RES` outputs 640 or 320) gives 4 colours at a time, chosen with `SETHIRESCOLORS [c1 c2 c3
  c4]`, and 80×60 text. Other colours are drawn as dither patterns
  (`SETDITHER "false` for the nearest instead).
- **The mouse:** `MOUSEPOS`, `CLICKPOS`, `BUTTONP/BUTTON?`, `BUTTON`; the
  pointer appears when one is first used.
- **Joysticks:** `JOYSTICK n` outputs the buttons held, e.g. `[up a]`;
  `JOYSTICKP n`. 0 is the keyboard, 1–4 controllers (see [Running in the
  emulator](#running-in-the-emulator) for game controllers).
- **Screen layouts:** `TEXTSCREEN/TS SPLITSCREEN/SS FULLSCREEN/FS`; `SCREENMODE` outputs which one is showing, as in UCBLogo. `SETSPLIT rows` sets the strip's height (1–29 rows, 5 at the start; twice as many in 640×480). `LASTERROR` prints the last error message again, with its line, for when it has scrolled away. In FULLSCREEN the picture stays whole while the prompt waits; the first key you type brings the text strip back (UCBLogo switches back as soon as it prompts).

## The language

X16 Logo follows UCBLogo (Berkeley Logo). Names are not case-sensitive;
`?` forms (`EMPTY?`) are the same as `P` forms (`EMPTYP`). Press **STOP**
(Ctrl+C or Pause/Break) to stop a running program.

```logo
to tree :size
if :size < 5 [stop]
fd :size lt 30 tree :size * 0.7 rt 60 tree :size * 0.7 lt 30 bk :size
end
```

<p align="center">
  <img src="assets/screenshots/editor.png" width="640" alt="The full-screen editor in 80 by 60 text, white on blue, showing six procedures of the worm game (worm.step, steer, turn, place.food, eat and faster) with the function keys F2 Save to F10 Quit along the bottom">
  <br><em>The full-screen editor at 80×60, with the procedures of <a href="examples/worm.lg">examples/worm.lg</a></em>
</p>

| Topic | Commands and operations |
|---|---|
| Arithmetic | `+ - * /` `SUM DIFFERENCE PRODUCT QUOTIENT MINUS REMAINDER MODULO ABS INT ROUND SQRT POWER RANDOM` (`(RANDOM start end)` too), `RERANDOM` (`(RERANDOM seed)`: the same numbers again); bits of 32-bit integers: `BITAND BITOR BITXOR BITNOT ASHIFT LSHIFT` (a negative shift goes right) |
| Maths | `SIN COS ARCTAN` (degrees; `(ARCTAN x y)`), `RADSIN RADCOS RADARCTAN EXP LN LOG10 FORM` |
| Comparison, logic | `= <> < > <= >=` `EQUALP NOTEQUALP LESSP GREATERP LESSEQUALP GREATEREQUALP NUMBERP WORDP LISTP EMPTYP MEMBERP SUBSTRINGP BEFOREP AND OR NOT`; as in UCBLogo, a condition of `AND OR NOT IF IFELSE TEST` may be a list, run only when needed: `and [:x > 0] [1 / :x > 2]`; letters compare without regard to case, unless `make "caseignoredp "false` (then `EQUALP MEMBERP MEMBER SUBSTRINGP BEFOREP` and `=` compare them exactly) |
| Words and lists | `FIRST BUTFIRST/BF LAST BUTLAST/BL FPUT LPUT LIST SENTENCE/SE WORD COUNT ITEM FIRSTS BUTFIRSTS/BFS MEMBER ASCII RAWASCII CHAR UPPERCASE LOWERCASE REVERSE GENSYM QUOTED` |
| Arrays | `{a b c}` `{a b}@0` `ARRAY MDARRAY LISTTOARRAY ARRAYTOLIST ARRAYP SETITEM MDITEM MDSETITEM .SETITEM .EQ .SETFIRST .SETBF` (up to 59,049 members); `FIRST` of an array outputs its origin, as in UCBLogo |
| Property lists | `PPROP GPROP REMPROP PLIST PLISTP PLISTS` |
| Variables | `MAKE THING :name LOCAL LOCALMAKE NAME NAMEP IGNORE` |
| Procedures | `TO … END` with optional inputs `[:x 5]`, a rest input `[:more]` and a default count; `OUTPUT/OP STOP BURY UNBURY BURIEDP BURIED` (BURY and UNBURY also take a contents list, `bury [[] [x] []]`); `PREPARSE name` (or a list, e.g. `preparse procedures`) parses procedures now rather than on their first call, so a game doesn't pause mid-play |
| Control | `RUN RUNRESULT IF IFELSE REPEAT REPCOUNT FOREVER FOR FOREACH WHILE UNTIL DO.WHILE DO.UNTIL TEST IFTRUE/IFT IFFALSE/IFF CASE COND WAIT BYE` (`WAIT` in 60ths of a second; `case :x [[[1 2] print "small] [else print "big]]`, `cond [[[:x < 0] op "neg] [else op "pos]]`: the chosen clause runs as part of the procedure, so `OUTPUT` and `STOP` in it act for the procedure) |
| Templates | `APPLY INVOKE`, with `[? * 2]`, `[?1 + ?2]`, `[[x] :x * 2]` or a procedure name; `#` and `?REST` in `FOREACH` and the five below |
| Higher-order | `MAP MAP.SE FILTER FIND REDUCE CASCADE`, as UCBLogo's library has them (several data lists for `MAP` and `MAP.SE`, words as data; `CASCADE`'s several template/start pairs, final template and `#`), but built in here: about twice as fast (`CASCADE` 10 times). [examples/hof.lg](examples/hof.lg) writes them in Logo |
| Sorting | `SORT list` (ours: UCBLogo has no SORT): numbers by value, then words (alphabetical, case ignored; with `make "caseignoredp "false` by character code, capitals first, as `BEFOREP`), then lists, then arrays, those two member by member; `(SORT list test)` with a test that says whether its first input goes first: `(sort :l [[a b] :a > :b])`. Stable: equal members keep their order. Lists nested more than 12 deep can't be compared. [examples/sort.lg](examples/sort.lg) is the same sort written in Logo |
| Errors | `CATCH THROW ERROR`; `THROW "ERROR`, `"TOPLEVEL`, `"SYSTEM` |
| Input, output | `PRINT/PR TYPE SHOW`; `.IMPLIEDSHOW "true` (ours) shows each value a line typed at the prompt leaves over, as a Haskell prompt does, instead of "You don't say what to do with" (inside procedures and RUN it is still an error); `READLIST/RL READWORD/RW READRAWLINE READCHAR/RC READCHARS/RCS KEYP/KEY?` (`READWORD` takes a backslash as making the next character ordinary; `READRAWLINE` keeps the line as typed); `PARSE "text` gives the list READLIST would, and `RUNPARSE` that list split at operators, as before running it (`runparse "|print 3+4|` gives `[print 3 + 4]`); `CLEARTEXT/CT` clears the text, `CURSOR` and `SETCURSOR [column row]` read and move the text cursor (from the top left of the text: the whole screen, or the strip under the graphics); variables that change `PRINT TYPE SHOW`: `PRINTDEPTHLIMIT` (lists nested that deep print as `...`), `PRINTWIDTHLIMIT` (members after that many print as `...`), `FULLPRINTP "true` (bars round words that wouldn't read back as themselves, `|a b|`, `||`) |
| Sound | `TONE hz 60ths` (PSG square wave on voice 16; waits until the note ends); `BGTONE hz 60ths` (queued, plays in the background on voice 15; `0` is a rest); voices 1-16 that play in the background, each with its own settings: `SETWAVE v "square/"triangle/"saw/"noise`, `SETPULSE v 0-63` (63 an even square), `SETVOLUME v 0-63`, `SETPAN v "left/"right/"both`, `SETENVELOPE v [attack decay sustain release]` (60ths; sustain a volume 0-63), `NOTE v pitch 60ths`, `NOTEON v pitch` / `NOTEOFF v`, `VOICEP/VOICE? v` (pitch in Hz or a note name such as `"c4`, `"f+3`, `"b-5`; voices 1-14 are free, as TONE and BGTONE have 15 and 16); voices 17-24 are FM (YM2151) and play an instrument, `SETINSTRUMENT v 0-162` or one of your own, `SETINSTRUMENT v [26 numbers]` (the ROM's patch format; `PATCHFILE "file n` and `PATCHNAME "file n` read one from a patch file, which `tools/fmpatches.py` makes from a WOPN or OPM bank), with its own envelope (17-22 are free, as BGPLAY and PLAY have 23 and 24); FM voices can wobble, through the YM2151's one LFO: `SETWOBBLE speed` (0-52 a second, shared by every FM voice) or `(SETWOBBLE speed "triangle/"saw/"square/"random)`, `SETVIBRATO v 0-7` (pitch: about 5 cents at 1 to 7 semitones at 7), `SETTREMOLO v 0-3` (volume); the PSG has no LFO, so voices 1-16 don't wobble; songs in the background: `PATTERN "name [[voice step step ...] ...]` (up to 8 tracks; a step is a quarter beat: a pitch, `-` to hold, `.` for silence, or `[pitch volume]` for a louder or softer note, 0-63 below the voice's volume; a `-` at the start of the next pattern holds a note across), `PLAYSONG [names]` / `LOOPSONG [names]` (while one plays, the new one starts when the pattern playing ends), `STOPSONG`, `SONGP/SONG?`, `SETTEMPO bpm`, `MUTE v` / `UNMUTE v`, `NEXTPATTERN` (at the next beat), `CURRENTPATTERN`, `BEATNUMBER`, `WHEN [beat] [...]`, `FADE 60ths` (fades the song out and stops it; a PLAYSONG or LOOPSONG meanwhile starts at full volume when the fade ends), `ERASEPATTERN "name` / `ERASEPATTERNS` (free a pattern's room, or all of it; patterns stay through LOAD, and a song playing stops first); a drum kit: a pattern's track `[kit step ...]` (one a pattern) whose steps are drums, `kick snare rim clap hat pedalhat openhat crash ride splash tom1`-`tom6 cowbell tambourine shaker bongo conga woodblock claves triangle`, or any General MIDI drum as `drum25`-`drum87`, `[kick hat]` for several at once (each a track of the 8), `[snare 30]` a softer one, `-` or `.` none; they are the X16 ROM's FM drums, played on the FM voices 17-22 the song's other tracks leave free (each loaded once and reused; up to 10 different drums in all the patterns, copied from the ROM through voice 24 when a pattern is defined); `SETDRUM drum voice pitch` plays a drum on a voice of its own instead, as a song's note there (a PSG voice's wave and envelope, an FM voice's instrument), `(SETDRUM drum)` the ROM's again; `MUTE "kit`/`UNMUTE "kit`; `QUIET SOUNDP/SOUND?`; `PLAY [t120 o4 l8 c d e f g2]` (YM2151 FM, X16 BASIC `FMPLAY` notation, waits until the tune ends), `BGPLAY [c e g]` (the same notation, queued and played in the background on FM voice 23 while the program runs on; QUIET and SOUNDP cover it too), `INSTRUMENT n` (ROM patch 0-162, as `FMINST`, for PLAY and BGPLAY) or `INSTRUMENT [26 numbers]` (one of your own) |
| Debugging | `TRACE name` (or a list, or a contents list) reports each call with its inputs, indented by depth, and what it outputs (`( fact 3 )` … `fact outputs 6`), and MAKE or PPROP of a traced variable or property list; `STEP name` shows each line of the procedure before running it and waits for Return; `UNTRACE UNSTEP TRACED STEPPED TRACEDP STEPPEDP`; `PAUSE` in a procedure gives a prompt named after it (`fact? `) where its local variables can be looked at and changed, and `CONTINUE/CO` (with a value: what PAUSE outputs) carries on; a mistake typed there stays in the pause, `THROW "TOPLEVEL` leaves every pause; `make "erract [pause]` pauses in the procedure where any uncaught error happens (ERRACT is run after the message, in that procedure) |
| Workspace | `PO/PRINTOUT POALL POPS PONS POPLS POT POTS` (procedures as typed, comments included), `TEXT DEFINE COPYDEF`, `TAG "name` and `GOTO "name` (on from that TAG in the same procedure, leaving any loops it is in), macros (`.MACRO` is TO for a procedure whose output list runs in its caller's place, so STOP, OUTPUT and LOCAL in it act for the caller; `.DEFMACRO` is DEFINE for one; `MACROP/MACRO?`; `MACROEXPAND [call]` outputs the list without running it), `ERASE/ER ERALL ERPS ERNS ERPLS ERN ERPL`, `PROCEDURES NAMES PLISTS CONTENTS`, `PRIMITIVES` (every built-in name, sorted), `PROCEDUREP PRIMITIVEP DEFINEDP` (and `?` forms), `ARITY name` (`[min default max]`, max -1 if unlimited), `FULLTEXT name` (the procedure as typed: a word for each line, comments and spaces kept, then `end`); `make "redefp "true` lets a program redefine any primitive (`ERASE` brings it back); `:LOGOVERSION` is 0.3 |
| Editor | `EDIT name` (or a list, or a contents list) `ED EDALL EDITALL EDPS EDNS EDPLS EDN EDPL`: an 80×60 full-screen editor; arrows, Home/End (or Ctrl+A/Ctrl+E), PgUp/PgDn, Backspace/Del, Tab (spaces to a multiple of 2, the indent F7 uses); **F2** saves the changes (and runs any instructions), **F10**, **Esc** or **STOP** quit without saving; **F3** cuts the cursor's line, **F4** copies it, **F5** pastes above the cursor's line (F3 or F4 again at once takes the next line too); **F6** finds: type the text in the bar at the bottom, **Return** or **Down** goes to the next match, **Up** the one before (wrapping round, upper and lower case alike), **Esc** closes the bar with the cursor on the match, and F6 again keeps the text for the next search in the same edit; **F1**, **F7**, **F8** and **F9** hand the text to the Logo procedure `EDIT.F1`, `EDIT.F7`, `EDIT.F8` or `EDIT.F9` (it takes the text as a list of lines and the cursor's line number, and outputs the new text), then open it again with the cursor on the same line (meanwhile the editor stays on screen saying "Working, please wait...", until the procedure prints or reads a key); a mistake in it shows on the status line and the text stays as it was; the library's **F8** asks which file (`CHOOSE.FILE`: the files and folders listed, Up/Down (a page on at the edge, keeping one line) and typing to narrow the list, Return to choose, Esc to give up; in SPLITSCREEN or FULLSCREEN it uses the whole text screen, then puts the layout back) and puts its lines in above the cursor's line; the library's **F9** saves a copy of the text as a file (type a new name, or choose a file; it asks before replacing one); the library's **F7** tidies the text (indents procedure bodies and open brackets by 2, one space between words, and outside brackets a space each side of `+ - * / = < > <= >= <>`, keeping minus signs that belong to what follows such as `5 -2` and `-:x`, and a space before a `~` at the end of a line; bars, quoted words, comments and data in brackets kept; each line stays a line); the library's **F1** shows `HELP` on the word at the cursor (in SPLITSCREEN or FULLSCREEN on the whole text screen), and a key goes back to the text; you can write your own; `(EDIT)` edits the same again; `EDITFILE "name` edits a text file itself (such as `STARTUP.LG`; empty if it isn't there yet): F2 writes it back, then reads it as `LOAD` does |
| Paging | `MORE` before anything long pages its output: `more print primitives`, `more poall`, `more dir`. At `-- more --`, Space shows a page more, Return a line more, STOP (or Esc, Q) stops |
| Prompt | Up and Down bring back the last 20 lines typed; Left/Right, Home/End (or Ctrl+A/Ctrl+E), Backspace and Delete edit the line |
| Disk | `CHOOSE.FILE prompt` lets the user pick a file from a list (Up/Down, typing narrows it, Return, Esc) and outputs its name, or the empty word; `(CHOOSE.FILE prompt "true)` also offers what was typed as a new name; `DIR` prints the folders (ending in `/`) and files; `FILES` and `DIRS` output them as sorted lists; each takes an optional pattern with `*` and `?`, case ignored, maybe in a folder: `(dir "*.lg)`, `(files "LOGOLIB/ARC*)`. `FILTER` narrows further: `filter [memberp "test ?] files` |
| Files | `SAVE "name` (everything `POALL` prints; says `x saved` for each procedure), `LOAD "name` (defines its procedures, saying `x defined`, runs its instructions, then `STARTUP`); `(SAVE "name "quiet)`, `(LOAD "name "quiet)` say nothing; streams `OPENREAD OPENWRITE OPENAPPEND OPENUPDATE CLOSE CLOSEALL SETREAD SETWRITE READER WRITER ALLOPEN EOFP/EOF?`, `ERASEFILE/ERF "name`; `OPENUPDATE "name` opens a file to read and write (making it if it isn't there) with its position at the end, `READPOS WRITEPOS` output the position of the `SETREAD`/`SETWRITE` file in bytes from 0 and `SETREADPOS n SETWRITEPOS n` move it (an update file has one position for both; at or past the end there's nothing to read); `READCHAR READCHARS` give every byte as it is (0-255), so binary files can be read, while `READLIST READWORD` end a line at CR, LF or CR LF; `SAVEL contents "name` (only those procedures, variables and property lists), `DRIBBLE "name` copies what is typed and shown into a file until `NODRIBBLE`, `SETPREFIX "folder` makes file names given to these commands relative to that folder (`PREFIX` outputs it; `setprefix []` for none; a name starting with `/` isn't changed) (up to 6 files open; `READLIST READWORD READCHAR READCHARS KEYP` read the `SETREAD` file, `PRINT TYPE SHOW PO` write to the `SETWRITE` file) |
| Memory | `RECYCLE GC NODES` |
| Turtle graphics | see [above](#turtle-graphics) |

**A start-up file:** if `STARTUP.LG` is next to `LOGO.PRG`, Logo loads it
before the first prompt, as `(LOAD "STARTUP.LG "QUIET)`: its procedures
and variables are there from the start, its other instructions run, and so
does its `STARTUP` list if it makes one. An error in it is reported and
the prompt comes as usual.

**The Logo library** is loaded the first time a program uses one of its
procedures (from `LOGOLIB/` next to `LOGO.PRG`; it costs nothing until
then): `CROSSMAP CASCADE.2 TRANSFER REMOVE REMDUP COMBINE PICK
ISEQ RSEQ CSEQ PUSH POP QUEUE DEQUEUE`, `ARC angle radius` (an arc round
the turtle, which stays put), `FILEP name`, `NAMELIST PLLIST PON POPL SAVEL`,
`BURYALL UNBURYALL BURYNAME UNBURYNAME`, `GLOBAL` (does nothing here:
there is no `SETXYZ` notation), the pen's `PE PX PPT PEN SETPEN SETBG
BG`, and (ours)
`ARCSIN ARCCOS` (degrees, like `SIN` and `COS`), `LEAD n speed` (the
heading for a shot of that speed to meet moving turtle `n`),
`TIMEIT list` and `(TIMEIT list times)` (runs the instructions and
prints the seconds they took, and the time each on average: time two
ways of doing something with the same count), and `LIBRARY`, which
lists the library's procedures without loading them.

[examples/](examples/) has Graham Hutton's minimax tic-tac-toe (from
*Programming in Haskell*, written independently in Logo), plain and with
the exercise's optimisations, and two pieces of music for the
built-in tracker: [songdemo.lg](examples/songdemo.lg) (a short tune,
`DEMO`), [kitdemo.lg](examples/kitdemo.lg) (a rock beat on the drum
kit, `DEMO`). [demos/](demos/) has larger programs that show off the
language, such as [holynight.lg](demos/holynight.lg) (Adolphe Adam's
"O Holy Night", 1847, public domain, with timpani, `HOLY.NIGHT`), and
[utils/](utils/) small procedures to copy into your own programs. `make
run` copies all three folders to the emulator's SD card.

## Requirements

| Tool | Version | Notes |
|---|---|---|
| [llvm-mos-sdk](https://github.com/llvm-mos/llvm-mos-sdk/releases) | v23.4.0+ | Default location `~/opt/llvm-mos` |
| [x16emu](https://github.com/X16Community/x16-emulator/releases) | R49+ | Only needed for `make run` / `make emu-test` |
| Host C compiler | clang or gcc with C2x | For the host test build |
| GNU make, bash | | |

Install llvm-mos (macOS shown; use `llvm-mos-linux.tar.xz` on Linux):

```sh
mkdir -p ~/opt
curl -L https://github.com/llvm-mos/llvm-mos-sdk/releases/latest/download/llvm-mos-macos.tar.xz \
  | tar -xJ -C ~/opt
xattr -dr com.apple.quarantine ~/opt/llvm-mos   # macOS only
```

Then point the build at your tools:

```sh
cp config.local.mk.example config.local.mk   # edit paths
```

## Building

```sh
make            # build both targets
make x16        # → build/x16/LOGO.PRG + LOGO.BNK, SELFTEST.PRG
make host       # → build/host/logo (native, with ASan/UBSan)
make test       # host build + test suite
make run        # launch LOGO.PRG in x16emu
make cart       # → build/x16/LOGO.CRT + LOGO.BIN, the ROM cartridge
make run-cart   # boot LOGO.CRT in x16emu, with an empty SD card
make emu-test   # unattended hardware self-test in x16emu
make emu-logo-test  # run tests/*.lg in x16emu (EMU_RAM=512 for 512 KB)
make emu-cart-test  # the same, booted from the cartridge (TESTS="..." for some)
make build/x16forth/LOGO.PRG LOGO_FORTH=1 X16_DIR=build/x16forth
                # Logo with Forth inside (the guide's chapter 55)
make size       # section sizes of the X16 build
```

### Running in the emulator

`make run` starts x16emu with `-scale 2`, with `build/x16` as the SD
card, and copies `examples/` there first, so `LOAD "examples/duel.lg`
works (then `DUEL`). `RUN_FLAGS` passes more x16emu
options:

```sh
make run RUN_FLAGS=-joy1                  # a game controller as joystick 1
make run RUN_FLAGS="-joy1 -joy2"          # two controllers, joysticks 1 and 2
make run RUN_FLAGS="-joy1 -sound none"    # options can be combined
make run RUN_FLAGS=-capture               # the emulator keeps the mouse
```

**The mouse:** without `-capture`, the X16's pointer follows the host
mouse only while the host pointer is inside the window, and the two
move at different rates, so with a trackpad the X16 pointer may not
reach every part of the screen. `-capture` gives the emulator the mouse
(and keyboard) until you release it (x16emu's README gives the key).

`-joy1` to `-joy4` connect up to four controllers, one per port.
`JOYSTICK 0` is the keyboard joystick and is always there (arrows, Z = B,
X = A, A = Y, S = X, D = L, C = R, Enter = Start, Shift = Select).

x16emu maps a modern controller onto an SNES controller **by position**:
the bottom face button is SNES B, the right one A, the left one Y and the
top one X. Logo reports the SNES names, so:

- **Xbox (and other Xbox-layout controllers):** the buttons are in the
  right places, but their letters are the other way round from the SNES
  (the Xbox A button gives `b`, X gives `y`, and so on). Nothing can be
  changed to fix this; the SNES letters are the ones a program sees on
  real hardware.
- **Nintendo Switch:** its letters match the SNES, but SDL reports
  Nintendo buttons by their printed letters, so by default A/B and X/Y
  come out swapped. Tell SDL to report positions instead and the
  letters match:

  ```sh
  SDL_GAMECONTROLLER_USE_BUTTON_LABELS=0 make run RUN_FLAGS="-joy1 -joy2"
  ```

  This setting is harmless for an Xbox controller, so it can be used
  when one of each is connected.

`forever [show list joystick 1 joystick 2 wait 10]` shows what each
controller is sending (Ctrl+C stops it).

`tools/emu_bench.sh build/x16test` times `tests/bench/*.lg` at real X16
speed (run `make emu-logo-test` first to build `build/x16test`).
`tools/emu_profile.sh a.lg b.lg N` gives an instruction-level profile of
the X16 build (per function and per source line) from an emulator trace.
`tools/emu_screenshot.sh prog.lg out.png` saves the X16 screen after a
program runs (shapes are exact; the emulator's GIF output may change colours).
These four are X16 Logo's settings for the tools in
[x16-kit/emutest](x16-kit/emutest/README.md), which work for any X16
program; `make kit-test` tests the kit itself.
`tools/palettes.py export` writes the palettes in
[utils/retropalettes.lg](utils/retropalettes.lg) as `.pal` and `.gpl`
files for drawing programs such as Pixelorama, in the colours the X16
shows (`--full` for all 256 colours); `tools/palettes.py import
file.pal` turns one back into a Logo procedure, and
[utils/palettefile.lg](utils/palettefile.lg) saves and reads the whole
palette on the X16 ([utils/README.md](utils/README.md)).

To run on real hardware, copy `build/x16/LOGO.PRG` **and** `LOGO.BNK`
(banked code) to the same directory on the SD card, then
`LOAD "LOGO.PRG"` and `RUN`. Copy the `LOGOLIB` folder too, for the
library. At least 336 KB of banked RAM is needed (every X16 has
512 KB); 512 KB gives a 240 KB heap, more RAM the full 256 KB. A
`LOGO.CFG` file beside `LOGO.PRG` can leave out the sound engine, the
games features or the 640x480 mode, giving their banks to the heap
(docs/reference/14-workspace-editor.md, LOGO.CFG). Or use a cartridge (below).

### Running from a cartridge

`make cart` puts X16 Logo in cartridge ROM: the program, its banked code
and the whole library, 192 KB in ROM banks 32–43. With the cartridge in,
the X16 starts Logo when it is switched on, with no SD card needed (hold
**Shift** while it starts to go to BASIC instead). Two files hold the
same ROM image:

- `build/x16/LOGO.BIN`: the raw image, 16 KB per bank from bank 32. This
  is the file to write to a real cartridge's ROM or flash (with an EPROM
  programmer, or the cartridge's own flashing tool), and what
  `x16emu -cartbin` takes.
- `build/x16/LOGO.CRT`: the emulator's cartridge format, with the banks
  marked as ROM: `x16emu -cart build/x16/LOGO.CRT`. `make run-cart` does
  this with an empty folder as the SD card.

Logo still runs from RAM: at start-up the cartridge copies the program
into memory, which takes a fraction of a second. Library files
(`LOGOLIB/...`) are read from the cartridge when they aren't on the SD
card. A copy on the SD card comes first, so a changed library file there
replaces the cartridge's. HELP's two files, `LOGOLIB/HELP.TXT` and
`LOGOLIB/HELP.IDX` (54 KB), aren't in the cartridge: copy them to a
`LOGOLIB` folder on the SD card for HELP and F1. `LOAD`, `SAVE` and the other file commands
use the SD card as usual. `FILES` and `DIR` list only the SD card. The
cartridge needs the same 336 KB of banked RAM or more.

### Host build environment variables

| Variable | Effect |
|---|---|
| `LOGO_BANKS=64` | Simulate a 512 KB machine (default 256 = 2 MB) |
| `LOGO_SCREEN=out.ppm` | Save the 320×240 graphics screen on exit |
| `LOGO_TRACE_SND=1` | Log sound calls to stdout |
| `LOGO_PROFILE=1` | Print heap, stack and call counters on exit |
| `LOGO_SCREENSUM=1` | Print `screen XXXXXXXX` (a checksum of the drawing) on exit |
| `LOGO_CFG=name` | Read this file instead of `LOGO.CFG` at start-up (modules left out) |

## Layout

```
docs/            plan and design notes
src/main.c       entry point
src/core/        portable interpreter core (Step 2+)
src/prims/       Logo primitives (in banked RAM on the X16)
src/hal/hal.h    hardware abstraction interface
src/hal/x16/     Commander X16 implementation (VERA, PSG, KERNAL, banks)
src/hal/x16/cart/  the cartridge's boot code (ROM bank 32)
src/hal/host/    native implementation for testing
lib/LOGOLIB/     the Logo library (one procedure per file, autoloaded)
examples/        example programs
assets/logo/     turtle emblem (generated by tools/make_logo.py)
tests/           golden-output tests
tools/           test and emulator scripts
x16-kit/         parts other X16 and llvm-mos projects can use on their own
.github/         CI: builds both targets and runs tests on every push
```

## License

MIT — see [LICENSE](LICENSE).
