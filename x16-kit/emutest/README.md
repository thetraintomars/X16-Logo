# emutest: testing, timing and profiling X16 programs in x16emu

Tools that run a Commander X16 program in the emulator, x16emu, and
read what it prints:

| Tool | What it does |
|---|---|
| `emutest.sh` | Golden-output tests: runs the program on each test input and compares what it printed with an expected file |
| `emubench.sh` | Times a program at real X16 speed, leaving out start-up and loading |
| `emuprofile.sh` | Counts the 6502 instructions run in each function and each source line of an llvm-mos program, from an x16emu trace |
| `emushot.sh` | Saves the screen at the end of a run as a PNG |

`emutest.h` is the program's side: the marker lines the tools look
for, and a measurement of how deep the C and 6502 stacks went. It is
written for llvm-mos C programs, but any program that prints the
markers works with the tools, whatever it is written in.

They need x16emu (tested with release 49), bash and python3;
`emuprofile.sh` also needs llvm-mos's `llvm-objdump` and
`llvm-dwarfdump`, and `emushot.sh` Python's Pillow.

## How a program talks to the tools

A program built for testing prints its output between marker lines.
x16emu's `-echo` option copies everything the program prints through
the KERNAL to the tools:

```text
@@BEGIN@@                 the output starts on the next line
...                       the output the tests compare
@@RAN@@                   optional: the end of the timed part
@@STACK c OF r HW h@@     optional: the deepest stack use
@@END@@                   the output has ended
```

Any line that starts and ends with `@@` is a marker, never output, so
you can add markers of your own.

The program reads its input, if it has any, from a file on the
emulated SD card: the tools copy each test there as `TEST.IN` (or the
name in `EMU_INPUT`).

With `emutest.h`:

```c
#include "emutest.h"

int main(void)
{
    emutest_fill();     /* first, for the stack report */
    emutest_begin();
    /* ... the program ... */
    emutest_ran();
    emutest_report();   /* @@STACK@@ */
    emutest_frame();    /* the screen for emushot.sh */
    emutest_end();      /* @@END@@, and the profiler's end marker */
    return 0;
}
```

- **The stack report:** `emutest_fill` writes a pattern over the
  unused parts of llvm-mos's C stack and of the 6502 stack (page 1),
  and `emutest_report` finds how much of each got used. `emutest.sh`
  fails a test that used more than 200 bytes of the 6502 stack (the
  rest is for interrupts) or left less than 256 bytes of the C stack.
  This assumes the program doesn't use the C heap (`malloc`), which
  shares the C stack's memory.
- **Printing:** the markers go through `fputs` to `stdout` unless you
  define `EMUTEST_PUTS(s)` before the `#include`. Define
  `EMUTEST_CODE` as an attribute to place the code of `emutest_report`
  and `emutest_frame`, for example in a banked-RAM section.
- **Screenshots:** `emutest_frame` asks x16emu to record the screen,
  waiting two sixtieths of a second before and after, so the picture
  is whole. `emushot.sh` saves the last screen recorded.
- **Other computers:** compiled for anything but the 6502, the stack
  and emulator parts do nothing, so the same program can be tested
  natively too.

## The example

`example/sum.c` reads whole numbers from `TEST.IN`, one a line, and
prints each running total; `example/tests/` has two tests. From the
`emutest` folder:

```sh
mkdir -p card
mos-cx16-clang -Os -g -o card/SUM.PRG example/sum.c
./emutest.sh card card/SUM.PRG example/tests/*.in
```

```text
ok    example/tests/big.in (1s, 2048 KB, C stack 82 of 32954, 6502 stack 53 of 256)
ok    example/tests/small.in (0s, 2048 KB, C stack 82 of 32954, 6502 stack 44 of 256)
emulator: 2 passed, 0 failed
```

A test passes when the program's output matches the test's
`.expected` file, line for line; otherwise `emutest.sh` prints the
differences. It exits with status 0 only if every test passed, so it
can run in a build or in CI.

Then, for example:

```sh
./emubench.sh card card/SUM.PRG example/tests/big.in
seq 1 50 > b.in; echo 1 > a.in
./emuprofile.sh card/SUM.PRG.elf card card/SUM.PRG a.in b.in 49
./emushot.sh card card/SUM.PRG example/tests/small.in sum.png
```

`emuprofile.sh` runs the program on two inputs and reports the
difference: here 49 more numbers, so dividing by 49 gives the cost of
one. Its per-line table needs the program built with `-g`; code
without line information, such as the C library's, is shown by its
function's name with "(no lines)". It reads x16emu's `-trace` output,
which runs to gigabytes, in `TMPDIR`.

## The tools' settings

Each script describes its settings at the top. The main ones:

| Setting | Used by | Meaning |
|---|---|---|
| `X16EMU` | all | the emulator (default `x16emu` on the PATH) |
| `EMU_INPUT` | all | the name a test is copied as (default `TEST.IN`) |
| `EMU_RAM` | emutest, emubench | banked RAM in KB, 8 to 2048 (default 2048) |
| `EMU_TIMEOUT` | emutest, emubench, emushot | seconds a run may take |
| `EMU_CART` | emutest | boot a cartridge (`.crt`) instead of the PRG |
| `EMU_PREPARE` | emutest | a program run before each test to put the files it needs on the card, or to skip it |
| `EMU_SDCARD` | emutest | run on a fresh copy of an SD card image (or a `.zip` of one, as x16emu's `sdcard.img.zip`) with the card folder's files copied onto it, so the ROM's own DOS serves them: x16emu's `-fsroot` takes names of only 79 characters in all, the DOS 255 (needs mtools, or macOS's `hdiutil`) |
| `HW_MAX`, `C_SPARE` | emutest | the stack limits |
| `TOP`, `ADDRS` | emuprofile | lines per table; counts per instruction address |
| `PYTHON` | emushot | a Python with Pillow (default `python3`) |

Copy the folder into your project, or call the scripts from where
they are: they find their own helpers (`trace_profile.py`) beside
themselves.

## Origin and licence

From [X16 Logo](../../README.md), where they run its 94 golden tests,
its benchmarks and its profiles. MIT licence (see `../LICENSE`).
