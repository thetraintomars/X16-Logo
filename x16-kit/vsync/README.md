# vsync — a 60 Hz task dispatcher for the Commander X16

One interrupt handler, chained in front of the KERNAL's, that runs a
program's background tasks once a frame (on VERA's VSYNC). From X16
Logo, where it plays the background sound queues and songs, samples the
mouse and moves turtles; X16 Logo builds from this folder (its settings:
`../../src/vsync_config.h`, its tasks: `../../src/hal/x16/vstasks.s`).

## What a program supplies

| | |
|---|---|
| `vs_tasks` | resident: one frame of its tasks. Called on VSYNC only, with the interrupted program's RAM bank saved (and put back after), so it may map whatever banks its tasks are in. |
| `vs_tasks_reset` | the tasks' state made ready, with interrupts off, before the first frame; callable from `VS_INSTALL_SECTION` |
| `vsync_config.h` (optional, on the include path) | `VS_INSTALL_SECTION`: where `vs_install` goes (default resident); `VS_OLD_VEC`, `VS_SAVE`, `VS_ON`: low-RAM addresses for the dispatcher's 7 bytes, so they cost no resident RAM (else reserved in `.bss`) |

## What it gives

| | |
|---|---|
| `vs_install()` | chain the handler in, once (later calls return at once) |
| `vs_remove()` | put the KERNAL's handler back (at exit); safe when not installed |
| `vs_on` | 1 while installed |
| `vera_save`, `vera_restore` | for a task that touches VERA: save and restore CTRL and data port 0's address (uses A) |

## Rules for a task

- It runs with interrupts disabled, in the middle of whatever the main
  program was doing, so it must be short: a frame is 133,000 cycles at
  8 MHz; aim for a few thousand at most.
- It may use A and X freely (the KERNAL saved them); it must save and
  restore Y and any zero page it uses.
- A task that touches VERA calls `vera_save` first and `vera_restore`
  after: the main program may be half-way through a VERA access.
- It talks to C only through variables each side writes alone, or with
  SEI around the C side's writes.

VERA raises other interrupts too (line, sprite collision, AFLOW): the
tasks run only on VSYNC, as they count frames. With no task doing
anything, a frame costs about 50 cycles.

## Files

| File | What |
|---|---|
| `vsync.S` | the dispatcher (assembled with the C preprocessor, for `vsync_config.h`) |
| `vsync.h` | `vs_install`, `vs_remove`, `vs_on` from C |
| `example/count.c`, `example/tasks.s` | a task that counts frames; the example checks it agrees with the KERNAL's clock, and stops after `vs_remove` |
| `test.sh` | builds the example and runs it in x16emu (`make kit-test` in X16 Logo) |
