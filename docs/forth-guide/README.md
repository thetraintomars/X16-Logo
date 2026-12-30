# Learning X16 Forth

A beginner's guide to Forth on the Commander X16 (FORTH.PRG). You don't
need to know anything about programming to start, or any Logo. Each
chapter builds on the one before, so read them in order, and type the
examples in as you go.

Every example in the guide has been run in X16 Forth: what a ```text
box shows is what Forth printed (tools/check_forth_guide.py checks it).

## Part 1: The language

1. [First steps](01-first-steps.md): starting Forth, numbers and the
   stack, arithmetic, printing, mistakes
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

## Part 2: The X16 (planned)

Pictures, the turtle, sound and music, keys and joysticks, sprites,
files, and Forth with Logo ([PLAN.md](PLAN.md)).
