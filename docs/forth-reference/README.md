# X16 Forth word reference

Every word in X16 Forth (FORTH.PRG), each in a few lines with an
example. It's for when you know what you want to do and need the exact
name or the order of the stack: what `/STRING` leaves, which way round
`FAR-MOVE` takes its addresses. To learn Forth from the start, read
[Learning X16 Forth](../forth-guide/README.md) instead.

The same text is built into X16 Forth: `HELP DUP` shows one entry,
`HELP` lists the groups below, and `HELP 7` the words in group 7. It
reads FHELP.TXT and FHELP.IDX, which go beside FORTH.PRG on the SD
card.

Each entry gives the word's *stack picture*, `( before -- after )`, the
top of the stack on the right, then what it does and an example with
what it prints. A name after the word (`VARIABLE name`) is read from
the line after it. Words marked *X16 Forth's own* aren't in the Forth
2012 standard; the rest are, so other Forth books describe them too.
Every example has been run in X16 Forth (tools/check_forth_guide.py).

In Logo with Forth inside, Logo's `FORTHHELP "dup` shows these entries.
Forth there has groups 1 to 11 (not HELP, MORE, EDIT, DIR, CD or DOS,
and no fast area or far memory) and, of the X16's words, SETPIXEL and
PIXEL; entries say where a word acts differently there, and FORTHHELP
adds a line after a word it hasn't got. The X16 Logo reference's Forth
page lists every difference.

## The language

1. [The stack](01-stack.md): DUP DROP SWAP OVER ROT, pairs, PICK ROLL,
   .S DEPTH, the return stack
2. [Arithmetic](02-arithmetic.md): + - * / MOD */, bits, mixed sizes
3. [Comparing and logic](03-logic.md): flags, = < > U< WITHIN, 0=
4. [Double numbers](04-doubles.md): D. D+ M+, 2CONSTANT 2VARIABLE
5. [Memory](05-memory.md): @ ! C@ C! +!, VARIABLE CONSTANT VALUE,
   CREATE ALLOT , HERE, FAST, FILL MOVE DUMP, structures
6. [Far memory](06-far-memory.md): FAR-BUFFER: FAR-UNUSED FAR@ FAR!
   FAR-C@ FAR-C! FAR-MOVE FAR-FILL
7. [Control](07-control.md): IF ELSE THEN, CASE, DO LOOP, BEGIN
   UNTIL, WHILE REPEAT, EXIT RECURSE
8. [Defining words and the compiler](08-defining.md): `:` `;`,
   IMMEDIATE, ' EXECUTE DEFER, CREATE DOES>, POSTPONE, [IF], MARKER
9. [Text and numbers out](09-text.md): EMIT TYPE ." . .R, BASE, <# #>,
   S" COUNT, COMPARE SEARCH SUBSTITUTE
10. [Input, errors and the system](10-input-system.md): KEY ACCEPT,
    PARSE-NAME, MS TIME&DATE, CATCH THROW ABORT", BYE, HELP
11. [Files and the SD card](11-files.md): INCLUDE, the file words, DIR
    CD DOS", EDIT

## The X16

12. [Pictures](12-pictures.md): LORES HIRES, SETPIXEL LINE FILLRECT,
    the palette
13. [The turtle](13-turtle.md): FD RT SETXY, the pen, FILLED, many
    turtles, turtles that move
14. [Sound and songs](14-sound.md): TONE PLAY NOTE, voices, PATTERN
    TRACK: PLAYSONG
15. [Joysticks and the mouse](15-input-devices.md): JOYSTICK, JOY-UP
    ..., MOUSEPOS BUTTON
16. [Sprites](16-sprites.md): SPRITE-LOAD SPRITE SPRITE-AT, hits,
    sprites that move

This page isn't part of the help text: `tools/make_help.py --forth`
builds FHELP.TXT and FHELP.IDX from the numbered files only.
