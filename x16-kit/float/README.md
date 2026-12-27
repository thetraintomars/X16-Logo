# Smaller float helpers for llvm-mos

`float.c` replaces six of llvm-mos's soft-float helpers with smaller
ones that give exactly the same results. Add it to any llvm-mos
program that uses `float`, on any 6502 target, and the program gets
about 1.7–1.9 KB smaller. Nothing else changes: no header, no calls to
make, no settings.

| Target | Without | With `float.c` | Saved |
|---|---|---|---|
| Commander X16 | 8,632 | 6,932 | 1,700 |
| Commodore 64 | 9,024 | 7,145 | 1,879 |
| Atari 8-bit (DOS) | 9,020 | 7,213 | 1,807 |

Sizes in bytes of `size_demo.c`, built with `-Os` (the same with or
without `-flto`), llvm-mos clang 24.0.0git (a40207a).

## What it replaces

The SDK's runtime library has hand-written 6502 code for adding,
subtracting, multiplying and dividing floats, but turning an integer
into a float, and comparing two floats, come from LLVM's generic C
code, which is large on the 6502:

| Helper | Used for | Library size |
|---|---|---|
| `__floatsisf` | `(float)` of a signed 32-bit integer | 914 |
| `__floatunsisf` | `(float)` of an unsigned 32-bit integer | 852 |
| `__lesf2`, `__ltsf2`, `__eqsf2`, `__nesf2` | `<=`, `<`, `==`, `!=` | 280 |
| `__gesf2`, `__gtsf2` | `>=`, `>` | 321 |
| `__unordsf2` | is either a NaN? | 95 |

The linker takes a helper from the library only when nothing in the
program defines it, so linking `float.c` is enough. Smaller integers
(`int`, `char`) are widened to 32 bits by the compiler first, so they
use these helpers too.

## Same results

- Conversions are IEEE single precision, rounded to nearest with ties
  to even, as the library's.
- Comparisons follow IEEE: `+0` equals `-0`, and with a NaN every
  ordered comparison is false and only `!=` is true.

`test_float.c` checks this on any computer with a C compiler,
against the computer's own floats: 8 million conversions (every
power-of-two boundary and random values) and 12 million comparisons
(zeros, infinities, NaNs, the smallest and largest numbers, and random
pairs):

```sh
cc -O2 -o test_float test_float.c && ./test_float
```

It prints `float helpers: ok`, or each value that differs.

## Using it

Copy `float.c` into your project and add it to your build, for
example:

```sh
mos-cx16-clang -Os -o game.prg game.c float.c
```

It works with link-time optimisation: the helpers are marked `used`,
because the compiler only decides to call them after LTO has run.

If your program keeps code in banked RAM, put `float.c` in resident
memory (the default), so code in every bank can reach it.

## Origin and licence

From [X16 Logo](../../README.md), where it saves the same amount of
resident memory, and has been in use since 2026-12-16. MIT licence (see
`../LICENSE`).
