# fm — the YM2151 (FM) for the Commander X16, through the ROM

The X16's FM chip through the ROM's audio bank: play a note string in
X16 BASIC's FMPLAY notation, load one of the ROM's 163 instruments, let
a note go; and a background queue of notes (YM2151 key codes) that a 60 Hz
task plays while the program runs on (on x16-kit/vsync). From X16 Logo
(PLAY, BGPLAY), which builds from this folder (its settings:
`../../src/fm_config.h`). On a PC, `fm_host.c` stands in: nothing is
played, but each call can be logged and the queue is played a tick at a
time.

**Status (2026-12-28):** step 1 of 2: the ROM bridge, the note string
and the queue. Step 2, the 8 FM voices (instruments of the ROM or one's
own, volume, pan, the LFO; Logo's NOTE engine, now
`src/hal/x16/voicefm.s`, `voices.c`, `lfo.c`), comes with psg's voices
(`../sound/README.md`).

## The API (fm.h)

| | |
|---|---|
| `fm_text()` | the note string's buffer (`FM_TEXT_MAX` = 255 characters, and 256 bytes more) |
| `fm_play_text(channel, len)` | play len characters of it on the channel (0-7); returns when played, or on the STOP key |
| `fm_patch(channel, patch)` | load ROM instrument 0-162 onto the channel (its own wobble off) |
| `fm_release(channel)` | let the note go |
| `fm_bg_add(kc, ticks)` | queue a key code (`FM_REST`: a rest) for ticks 60ths; false if full (128); installs the dispatcher the first time |
| `fm_bg_busy()`, `fm_bg_patch(patch)`, `fm_bg_quiet()` | the queue: playing?; its instrument; empty it and let its note go |
| `fm_task()`, `fm_task_reset()` | the queue's 60 Hz task, for the program's `vs_tasks` (with `FM_BANK` mapped) and `vs_tasks_reset` |
| `fm_host_tick()`, `fm_host_trace` | on a PC: one tick of the queue; a log of each call |

## Settings (fm_config.h, optional)

`FM_BANK` (the code's and the queue's bank; resident if not set),
`FM_TASK_SECTION`, `FM_ZP_SAVE` (11 bytes of low RAM saved around ROM
calls), `FM_TEXT` (a low-RAM address for the note string, else reserved
in `.bss`), `FM_BG_CHANNEL` (default 7). `fm_place.h` says what each
means; the file is read by the assembler too, so only `#define`s.

## Files

| File | What |
|---|---|
| `fm.h`, `fm_place.h` | the API; the settings |
| `fm.c` | the queue's C side and the note string's buffer (X16) |
| `fm_rom.S` | the ROM calls, saving the zero page the ROM uses (X16) |
| `fm_task.S` | the queue's 60 Hz task (X16) |
| `fm_host.c` | the PC stand-in |
| `example/tune.c`, `example/tune.h`, `example/tasks.s` | plays a few notes through the ROM's player, then queues three and watches the queue |
| `test/test_fm.c` | the same on a PC: both must print `example/tests/tune.expected` |
| `test.sh` | both (`make kit-test` in X16 Logo) |

Needs x16-kit/vsync on the X16.
