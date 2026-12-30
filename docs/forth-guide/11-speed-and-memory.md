# Speed and memory

Forth is fast, and the X16 has more memory than its 64 KB of addresses
can see at once. This chapter is about both: why Forth programs run
quickly, how to measure them, and the X16 Forth's three kinds of memory
for your data, from the fastest to the largest.

## Why Forth is fast

Three things from the earlier chapters add up:

- **The stack** is a few bytes in the 6502's fastest memory, its *zero
  page*, which the processor reaches in fewer steps than anywhere else.
- **No names at run time.** Words are looked up in the dictionary once,
  when they're compiled (chapter 10); running a word never searches for
  anything.
- **Machine code.** X16 Forth compiles each definition into 6502
  instructions, and copies small words like `DUP`, `+`, `@` and `<`
  straight into it instead of calling them.

A loop adding up the numbers to 1000, a hundred times over, takes X16
Forth under two seconds; the same in X16 Logo takes over two minutes.

## Measuring

`TIME&DATE` ( -- sec min hour day month year ) reads the X16's clock.
For timing, only the minutes and seconds matter:

```forth
: now ( -- seconds )  time&date 2drop 2drop 60 * + ;
```

A word that runs another word many times and says how long it took:

```forth
: timed ( xt n -- )  now >r  0 do dup execute loop drop  now r> - . ." seconds" cr ;
```

`>R` puts a number on the return stack for a while (chapter 10), out of
the way of the loop, and `R>` brings it back. Then, on a real X16:

```forth norun
: work ( -- )  0 1000 0 do i + loop drop ;
' work 100 timed
```

```text
1 seconds
```

The clock counts whole seconds, so time something that takes a few
seconds: run it more times until it does. (The emulator may have no
clock set, and say 0.)

## Data space

Everything so far has gone into *data space*: variables, arrays,
`CREATE`d tables, strings you keep. It is 24 KB, and `UNUSED` says how
much is left. Data space is banked memory on the X16, from address
$A000 up, so each `@` and `!` there briefly switches a bank in: quick,
but not the quickest.

## The fast area

X16 Forth keeps 8 KB of ordinary memory as a *fast area*. After `FAST`,
everything that would go into data space (variables, `CREATE`, `ALLOT`,
`,`) goes there instead; `BANKED` goes back to data space:

```forth
fast
variable count
create table 10 cells allot
banked
```

The two places each have their own `HERE`, and `UNUSED` gives the room
in the one in use:

```forth
fast unused 8000 > . banked
unused 8000 > .
```

```text
-1
-1
```

A variable in the fast area works exactly as any other, but compiled
code reaches it in a single instruction. Keep your busiest variables
there: the ones a loop uses every time round. A loop with two variables
in the fast area runs more than twice as fast as with them in data
space.

```forth
: count-to ( n -- )  0 count !  0 do 1 count +! loop ;
5000 count-to count ?
```

```text
5000
```

`MARKER` (chapter 3) puts both places back, and which one was in use.

## Far memory

The X16 can have up to 2 MB of banked memory, far more than any
address can reach. X16 Forth gives every bank it isn't using itself to
*far memory*: about 1.8 MB on a 2 MB X16, about 200 KB on 512 KB.

A far address is a double number (chapter 8): two cells, enough for
any byte of those megabytes. `FAR-BUFFER:` ( u "name" -- ) takes u bytes
of far memory and names them; the name gives the far address of the
first. `FC@` `FC!` fetch and store bytes there, and `F@` `F!` cells, as
`C@ C! @ !` do in data space:

```forth
40000 far-buffer: big
65 big fc!
big fc@ .
1234 big 100 m+ f!
big 100 m+ f@ .
```

```text
65
1234
```

`M+` ( d n -- d ) adds a single number to a double, so `BIG 100 M+` is
the far address 100 bytes into the buffer. `M+` takes its number as
signed, so for 32,768 bytes or more in, make the number a double too
and use `D+`: `BIG 39999 0 D+` (the 0 is the double's high cell).
40,000 bytes is more than data space has altogether, and far memory
has far more:

```forth
far-unused d.
```

```text
1770432
```

(On a 2 MB X16; the number is the bytes of far memory left.)
`FFILL` ( fa u c -- ) and `FMOVE` ( fa1 fa2 u -- ) fill and copy far
memory, the far `FILL` and `MOVE`:

```forth
big 40000 0 ffill
big 39999 0 d+ fc@ .
```

```text
0
```

Far memory is the slowest of the three (each byte works out its bank),
so it suits big things used a piece at a time: a level of a game, a
long table, a picture's worth of data.

## Choosing

| Kind | How much | Speed | For |
|---|---|---|---|
| The stack | a few dozen numbers | fastest | the numbers a word is working on |
| The fast area (`FAST`) | 8 KB | very fast | busy variables and small tables |
| Data space | 24 KB | fast | most variables, arrays, strings |
| Far memory (`FAR-BUFFER:`) | up to 1.8 MB | slower | big data |

Write a program the plain way first, with everything in data space.
If it's too slow, time it, find the busiest words, and move their
variables into the fast area; a program rarely needs more.

## Things to try

1. Time `WORK` from this chapter on a real X16 with 100, then 200 runs.
2. Move `COUNT` back into data space (`BANKED`) and time `COUNT-TO` both
   ways.
3. Make a far buffer of 50,000 bytes, store the numbers 0 to 255 over
   and over, and add up the first 1000.
4. How much far memory does your X16 have? `FAR-UNUSED D.` at the start
   tells you.
