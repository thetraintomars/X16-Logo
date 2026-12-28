# psg — VERA's PSG for the Commander X16

Tones on the 16 PSG voices, and a background queue of notes that a 60 Hz
task plays while the program runs on (on x16-kit/vsync). From X16 Logo,
which builds from this folder (its settings: `../../src/psg_config.h`).
On a PC, `psg_host.c` stands in: no sound, but the same checksum of every
PSG register byte written, and the queue played a tick at a time, so a
program's golden tests can compare its sound on a PC and on the X16, as
Logo's do.

**Status (2026-12-28):** step 1 of 2: tones and the queue. Step 2, the
16 voices with waves, pan and envelopes (Logo's NOTE engine, now
`src/hal/x16/voices.c` and `voiceirq.s`), is next. FM is a folder of its
own, `x16-kit/fm`, after this one (`../sound/README.md` has the plan).

## The API (psg.h)

| | |
|---|---|
| `snd_tone(voice, hz, volume)` | a 50% square wave on both speakers (voice 0-15, volume 0-63), until `snd_off` |
| `snd_off(voice)`, `snd_all_off()` | silence |
| `snd_bg_add(hz, ticks)` | queue a note (hz 0: a rest) for ticks 60ths; false if the queue (16) is full; installs the dispatcher the first time |
| `snd_bg_busy()` | true until the last queued note has ended |
| `psg_bg_quiet()` | empty the queue, silence its voice |
| `snd_task()`, `snd_task_reset()` | the queue's 60 Hz task, for the program's `vs_tasks` and `vs_tasks_reset` |
| `snd_checksum()`, `snd_sum_byte(b)` | with `PSG_CHECKSUM`: the sum of every byte written (X16: read back from VRAM); other sound code may add its own bytes |
| `SND_FREQ_WORD(hz)` | the PSG frequency word for hz |
| `psg_host_tick()`, `psg_host_trace` | on a PC: one tick of the queue; a trace of each note |

## Settings (psg_config.h, optional)

`PSG_BANK` (psg.c's bank; resident if not set), `PSG_TASK_SECTION`
(the task's section), `PSG_QUEUE` (a low-RAM address for the queue's
85 bytes), `SND_BG_VOICE` (default 15), `SND_VOLUME` (63),
`PSG_CHECKSUM`. `psg_place.h` says what each means; the file is read by
the assembler too, so only `#define`s.

## Files

| File | What |
|---|---|
| `psg.h`, `psg_place.h` | the API; the settings |
| `psg.c` | tones and the queue's C side (X16) |
| `psg_res.c` | the checksum, resident (X16) |
| `psg_task.S` | the queue's 60 Hz task (X16) |
| `psg_host.c` | the PC stand-in |
| `example/beep.c`, `example/sounds.h`, `example/tasks.s` | plays tones on every voice and prints their checksum, then queues three notes and watches the queue |
| `test/test_psg.c` | the same on a PC: both must print `example/tests/beep.expected` |
| `test.sh` | both (`make kit-test` in X16 Logo) |

Needs x16-kit/vsync on the X16.
