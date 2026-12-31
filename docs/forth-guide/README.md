# Learning X16 Forth

A beginner's guide to Forth on the Commander X16 (FORTH.PRG). You don't
need to know anything about programming to start, or any Logo. Each
chapter builds on the one before, so read them in order, and type the
examples in as you go.

Every example in the guide has been run in X16 Forth: the output shown
under an example is what Forth printed (tools/check_forth_guide.py
checks it).

## Part 1: The language

1. [First steps](01-first-steps.md): starting Forth, numbers and the
   stack, arithmetic, printing, mistakes, HELP
2. [The stack](02-the-stack.md): stack pictures, DUP DROP SWAP OVER
   ROT, working things out on the stack
3. [Your own words](03-your-own-words.md): `:` and `;`, comments, words
   made of words, MARKER, keeping words in files with EDIT and INCLUDE
4. [Choosing](04-choosing.md): comparisons and flags, IF ELSE THEN,
   CASE, AND OR INVERT, MIN MAX ABS
5. [Repeating](05-repeating.md): DO LOOP, +LOOP, BEGIN UNTIL, BEGIN
   WHILE REPEAT, LEAVE, and stopping a word with Ctrl+C
6. [Variables and constants](06-variables.md): VARIABLE @ ! +!,
   CONSTANT, VALUE TO, and when to use the stack instead
7. [Memory and arrays](07-memory.md): addresses, CREATE ALLOT, tables
   with `,`, bytes, FILL ERASE MOVE
8. [Text](08-text.md): characters, strings, ACCEPT, columns, other
   bases, pictured numbers, double numbers
9. [When things go wrong](09-when-things-go-wrong.md): Forth's
   messages, testing words, ABORT", CATCH and THROW
10. [How Forth works](10-how-forth-works.md): the dictionary, compiling,
    IMMEDIATE and POSTPONE, EXECUTE, DEFER, CREATE DOES>, RECURSE
11. [Speed and memory](11-speed-and-memory.md): why Forth is fast,
    timing, the fast area, far memory

## Part 2: The X16

12. [Pictures](12-pictures.md): the graphics screen, pixels, lines,
    rectangles and shapes, colours and the palette
13. [The turtle](13-the-turtle.md): moving and turning, shapes,
    spirals, a tree, many turtles
14. [Sound and music](14-sound-and-music.md): tones, notes and voices,
    PLAY, songs with drums
15. [Keys, joysticks and the mouse](15-keys-joysticks-mouse.md):
    waiting, reading keys and game pads, a game loop
16. [Sprites and moving turtles](16-sprites.md): images, showing and
    moving sprites, when they meet, turtles that move
17. [Files and the SD card](17-files.md): DIR, INCLUDE, writing and
    reading files, saving as Forth, DOS commands
18. [Fractions with whole numbers](18-fixed-point.md): fixed point,
    choosing a scale, typing fractions in, a thrown ball, sines and
    cosines, a cube in 3D, a fractal fern and zooming in
19. [Forth and Logo](19-forth-and-logo.md): Logo with Forth inside,
    FORTHDEFINE, fractions between the two, which language for what

## The word reference

When you know what you want to do and need a word's exact name or
stack picture, look in the [X16 Forth word reference](../forth-reference/README.md):
every word, grouped by what it does, each with an example. The same
text is inside Forth: type `HELP DUP` at the prompt (chapter 1).
