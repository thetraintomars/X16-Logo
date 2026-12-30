# Learning X16 Logo

A beginner's guide to programming the Commander X16 in Logo. You don't
need to know anything about programming to start. Each chapter builds
on the one before, so read them in order, and type the examples in as
you go: reading about programming is much less fun than doing it.

The first part is about pictures and sound. Along the way it teaches
the ideas every programmer uses: giving exact instructions, repeating
them, naming them so you can use them again, and changing them with
inputs. The second part is about information: words, lists, and
programs that remember things and talk to you. The third part is about
finding and fixing mistakes: testing, the debugging tools, and making
programs fast enough.

## Part 1: Pictures and sound

1. [First steps](01-first-steps.md): typing at the prompt, mistakes
   and how to fix them, getting help
2. [Meet the turtle](02-turtle.md): drawing by moving
3. [Doing it again: REPEAT](03-repeat.md): shapes, stars and circles
4. [Your own commands: procedures](04-procedures.md): teaching Logo
   new words, the editor, saving your work
5. [Inputs](05-inputs.md): one procedure, many sizes
6. [Colour](06-colour.md): pens, backgrounds, filling and writing
7. [Sound and music](07-sound.md): beeps, notes, tunes and
   instruments
8. [Where is the turtle?](08-where.md): coordinates, headings and
   graphs
9. [Chance](09-random.md): random numbers, random walks, decisions
   with IF and random music
10. [Growing patterns](10-recursion.md): procedures that use
    themselves, spirals, trees and snowflakes
11. [Many turtles](11-turtles.md): several turtles, turtles that move
    by themselves, and events with WHEN

## Part 2: Words, lists and programs that talk back

12. [Boxes with names](12-variables.md): variables with MAKE and LOCAL
13. [Words](13-words.md): taking words apart and putting them together
14. [Lists](14-lists.md): sentences, shopping lists and random stories
15. [Procedures that answer](15-output.md): OUTPUT and yes-or-no
    questions
16. [Recursion with words and lists](16-recursion-lists.md): counting,
    reversing, keeping and changing items
17. [Choosing what to do](17-choosing.md): IF, COND and CASE
18. [Talking to the user](18-talking.md): questions, quizzes and
    stories
19. [Keys and the mouse](19-keys.md): drawing with keys, steering, and
    the mouse
20. [Keeping things](20-keeping.md): arrays, property lists and files

## Part 3: Finding and fixing mistakes

21. [Reading error messages](21-errors.md): what each one means and
    where it points
22. [Testing: knowing it works](22-testing.md): answers first, and a
    `check` procedure
23. [Mistakes everyone makes](23-common-bugs.md): brackets, quotes,
    minus signs, stop rules and more
24. [Looking inside a program](24-looking-inside.md): printing values
    and TRACE
25. [Step by step](25-step-by-step.md): STEP, PAUSE and CONTINUE
26. [When things go wrong](26-when-it-goes-wrong.md): ERRACT, CATCH,
    THROW and ERROR
27. [Three bugs, found and fixed](27-case-studies.md): a tree, a quiz
    and a game
28. [Is it fast enough?](28-speed.md): TIMEIT, choosing the faster
    way, and making room

## Part 4: Advanced programming

29. [Loops of every kind](29-loops.md): REPEAT, WHILE, UNTIL, FOR,
    FOREACH and FOREVER, and which to choose
30. [More ways to choose](30-choosing-more.md): CASE and COND in depth,
    RUN, RUNRESULT, and TAG and GOTO
31. [Project: a unit converter](31-converter.md): a menu program built
    in small pieces
32. [Procedures as data](32-procedures-as-data.md): APPLY, INVOKE and
    templates
33. [MAP, FILTER and FIND](33-map-filter.md): the patterns from chapter
    16, built in
34. [REDUCE and CASCADE](34-reduce-cascade.md): boiling a list down,
    and doing a job again and again
35. [Writing your own](35-writing-your-own.md): procedures that take
    procedures, and procedures that make them
36. [Organising data](36-data.md): stacks, queues, records, trees,
    files you can jump around in, changing data from inside a
    procedure, and bits
37. [Making your own control words](37-macros.md): macros and backquote
38. [Project: a calculator](38-calculator.md): reading, understanding
    and working out a sum

## Part 5: Advanced graphics

39. [640 by 480](39-hires.md): HIRES, the four colour slots,
    dithering, and choosing a mode
40. [Changing colours without drawing](40-palette.md): SETPALETTE,
    skies, colour cycling, water and fades
41. [Drawing and undrawing](41-pen-modes.md): pen modes, moving shapes
    with PENREVERSE, and a rubber band
42. [Pixels](42-pixels.md): SETPIXEL, PIXEL, LINE and FILLAT; graphs,
    the chaos game, the Mandelbrot set and falling sand
43. [Turtle shapes](43-shapes.md): designing shapes, facing the right
    way, flip-book animation, Atari shapes
44. [Tiles](44-tiles.md): designing tiles, levels from words, and
    which tile a turtle is on
45. [Stretching, turning and 3D](45-geometry.md): SCRUNCH, turning
    shapes, and wireframes in perspective
46. [Animation](46-animation.md): frames, gravity and bouncing, sound
    in time, and several things at once

## Part 6: Advanced sound

47. [What a sound is made of](47-sound-parts.md): voices, NOTE, note
    names, waveforms, volume, panning and envelopes
48. [Several voices](48-several-voices.md): chords, a tune over a
    bass, the FM voices, and vibrato and tremolo
49. [Rhythm and drums](49-drums.md): beats and tempo, drums from both
    chips, and a beat written as a word
50. [A tracker in Logo](50-logo-tracker.md): patterns from lists,
    played with WHEN
51. [The built-in tracker](51-patterns.md): PATTERN and songs that
    play in the background, step volumes, held notes and drum kits
52. [Music that changes](52-changing-music.md): sections, layers,
    tempo, fading, and pictures in time with the beat
53. [Sound effects with music](53-effects.md): sharing the voices,
    effects that slide, borrowing a voice, priorities
54. [A soundtrack, and what's coming](54-soundtrack.md): the sound for
    a small game, and MIDI and music files to come

## Part 7: Faster with Forth

For Logo with Forth inside, a separate version of X16 Logo.

55. [Faster with Forth](55-forth.md): moving a slow procedure into
    Forth, FORTH, FORTHLOAD and FORTHDEFINE, Logo deciding and Forth
    working

## How to read this guide

Lines in boxes like this are things to type at the `?` prompt. Press
Return at the end of each line:

```logo
print [Hello!]
```

Logo doesn't mind capitals or small letters, so `PRINT`, `print` and
`Print` are all the same. This guide uses small letters, which are
easier to type.

Each chapter ends with **Things to try**: small puzzles that use what
the chapter showed. There's no single right answer to most of them.

Every procedure in a chapter is also in a file in `examples/guide`, so
you can load a chapter's procedures instead of typing them (chapter 4
explains loading).

When you know what you want to do but not the exact name, or the order
of the inputs, look in the [language reference](../reference/README.md).
It has every command and operation, each in a few lines with an
example, grouped by what they do. The same text is inside Logo: type
`help "fd` at the prompt, or press F1 in the editor (chapter 1).

## Where this guide came from

The order of topics follows the beginner's manuals written for Logo on
home computers in the early 1980s: Commodore 64 Logo, a Commodore Logo
book for children, and Radio Shack's Color Logo. The text and examples
are new and written for the X16. If you want to go further after this
guide, *Computer Science Logo Style* by Brian Harvey and the *Berkeley
Logo User Manual* describe the same dialect of Logo in depth.
