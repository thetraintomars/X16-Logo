# X16 Logo language reference

Every command and operation in X16 Logo, each in a few lines with an
example. It's for when you know what you want to do and need the exact
name or the order of the inputs: how COND is laid out, what MAP takes,
which way REDUCE works. To learn Logo from the start, read the
[beginner's guide](../guide/README.md) instead: under each part below
are the guide chapters that explain it.

The same text is built into Logo. At the prompt, `HELP "FD` shows one
entry, `HELP` lists the groups below, and `HELP 7` lists the names in
group 7. In the editor, F1 shows the help for the word at the cursor.

Each entry gives how to type the command, what it does, and an example
with what it prints. Inputs in square brackets are lists; a whole form
in round brackets takes more or fewer inputs than usual. Code fits 40
columns, so it reads the same on the X16's narrow screen. Names marked
(Library) are procedures in LOGOLIB, loaded the first time you use them.

## Part 1: Data

1. [Numbers](01-numbers.md): arithmetic, random numbers, the maths
   functions (SQRT, SIN, ARCTAN, POWER ...), working with bits
2. [Comparing and logic](02-logic.md): =, <, >, what kind of thing a
   value is (NUMBERP, WORDP, LISTP ...), AND, OR, NOT
3. [Words and lists](03-words-lists.md): taking them apart (FIRST,
   BUTFIRST, ITEM ...), putting them together (WORD, LIST, SENTENCE,
   FPUT ...), searching, letters and case
4. [Arrays and property lists](04-arrays-plists.md): arrays and how to
   change them in place, arrays of more than one dimension (MDARRAY),
   property lists
5. [Variables and procedures](05-variables-procedures.md): MAKE,
   THING, LOCAL, defining procedures with TO and DEFINE, inputs with
   default values

Guide: [Boxes with names](../guide/12-variables.md),
[Words](../guide/13-words.md), [Lists](../guide/14-lists.md),
[Keeping things](../guide/20-keeping.md),
[Organising data](../guide/36-data.md).

## Part 2: Control flow

6. [Control](06-control.md): choosing (IF, IFELSE, CASE, COND),
   repeating (REPEAT, WHILE, FOR, FOREVER ...), running a list of
   instructions, WAIT and TIMER, errors (CATCH, THROW, LASTERROR)
7. [Templates and higher-order](07-templates.md): running a template
   (APPLY, INVOKE), doing something to every member (FOREACH, MAP,
   FILTER, REDUCE ...)

Guide: [Choosing what to do](../guide/17-choosing.md),
[Loops of every kind](../guide/29-loops.md),
[More ways to choose](../guide/30-choosing-more.md),
[Procedures as data](../guide/32-procedures-as-data.md),
[MAP, FILTER and FIND](../guide/33-map-filter.md),
[REDUCE and CASCADE](../guide/34-reduce-cascade.md).

## Part 3: Finding mistakes, text in and out

8. [Debugging and memory](08-debugging.md): watching a program (TRACE,
   STEP), pausing it, timing it (TIMEIT), how much memory is free
9. [Text in and out](09-text-io.md): PRINT, TYPE, SHOW, reading what
   is typed (READLIST, READCHAR ...), the text screen and its cursor

Guide: part 3, from [Reading error messages](../guide/21-errors.md) to
[Is it fast enough?](../guide/28-speed.md);
[Talking to the user](../guide/18-talking.md).

## Part 4: Graphics

10. [The turtle](10-turtle.md): moving and turning, the screen's
    edges, the pen, colours and the palette, filling shapes
11. [Turtles, motion and events](11-turtles-events.md): several
    turtles (TELL, ASK), shapes, turtles that move by themselves, WHEN
    events, the mouse and joysticks
12. [Pixels, tiles and the screen](12-pixels-tiles-screen.md): drawing
    without a turtle, tiles, the 640 by 480 mode, screen layouts
    (SPLITSCREEN, SETSPLIT ...)

Guide: [Meet the turtle](../guide/02-turtle.md),
[Colour](../guide/06-colour.md), [Many turtles](../guide/11-turtles.md),
[Keys and the mouse](../guide/19-keys.md), and part 5, from
[640 by 480](../guide/39-hires.md) to [Animation](../guide/46-animation.md).

## Part 5: Sound

13. [Sound](13-sound.md): beeps and tunes (TONE, PLAY), voices and
    envelopes, FM instruments and their wobble, songs with PATTERN,
    the drum kit

Guide: [Sound and music](../guide/07-sound.md), and part 6, from
[What a sound is made of](../guide/47-sound-parts.md) to
[A soundtrack](../guide/54-soundtrack.md).

## Part 6: Your programs and files

14. [Workspace and editor](14-workspace-editor.md): listing and
    erasing what you've defined, burying it, the editor, HELP
15. [Files and disk](15-files.md): saving and loading programs,
    STARTUP.LG, folders, reading and writing files

Guide: [Your own commands](../guide/04-procedures.md) (the editor and
saving), [Keeping things](../guide/20-keeping.md) (files).

## Part 7: Forth

16. [Forth](16-forth.md): FORTH, FORTHLOAD, FORTHDEFINE and FORTHCALL,
    in Logo with Forth inside

Guide: [Faster with Forth](../guide/55-forth.md).

This page isn't part of the help text: `tools/make_help.py` builds
LOGOLIB/HELP.TXT and HELP.IDX from the numbered files only.
