# psg — VERA's PSG for the Commander X16

Tones on the 16 PSG voices, a background queue of notes that a 60 Hz
task plays while the program runs on (on x16-kit/vsync), and voices
with waves, speakers and envelopes, stepped by another 60 Hz task. From X16 Logo,
which builds from this folder (its settings: `../../src/psg_config.h`), as
X16 Forth does (`../../forth/src/psg_config.h`). On a PC, `psg_host.c` stands in: no sound, but the same checksum of every
PSG register byte written, and the queue played and the voices stepped
a tick at a time (with the task's arithmetic, so the levels agree), so a
program's golden tests can compare its sound on a PC and on the X16, as
Logo's do.

**Status (2026-12-28):** done: tones, the queue, and the voices (Logo's
NOTE engine, from its `src/hal/x16/voices.c` and `voiceirq.s`). FM is a
folder of its own, `x16-kit/fm`. Logo's songs and drum kit stay Logo's
for now, driving these voices through `psgv_ev_note`
(`../sound/README.md` has the plan).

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
| `voice_shape(v, peak, sustain, attack, decay, release)` | voice v's envelope for its next notes: levels 0-63, rates in levels × 256 a tick (`VOICE_NOW`: a jump) |
| `voice_wave(v, wave, width)`, `voice_pan(v, pan)` | `VOICE_PULSE` (width 0-63), `_SAW`, `_TRIANGLE`, `_NOISE`; `VOICE_LEFT`, `VOICE_RIGHT` or both |
| `voice_start(v, freq, ticks)`, `voice_release(v)` | a note of frequency word freq for ticks 60ths (0: held), then its release; let it go now |
| `voice_busy(v)`, `voice_level(v)`, `psgv_any()`, `psgv_quiet()` | sounding? (its release included); its level now; any?; all silent and free now |
| `psgv_task()` | the voices' 60 Hz task, for `vs_tasks` (with `PSGV_BANK` mapped) |
| `psgv_ev_note`, `psgv_ev_off` | from a program's own task, in assembly: start a note (with the voice's envelope, `psgv_ev_d` quieter, and `PSGV_FADE`), let one go (Logo's songs) |
| `psg_host_tick()`, `psgv_host_tick()`, `psg_host_trace` | on a PC: one tick of the queue, of the voices; a trace of each note |
| `psgv_host_note(v, freq, d)`, `psgv_host_off(v, d)` | on a PC: `psgv_ev_note` and `psgv_ev_off` |

## Settings (psg_config.h, optional)

`PSG_BANK` (psg.c's bank; resident if not set), `PSG_TASK_SECTION`
(the task's section), `PSG_QUEUE` (a low-RAM address for the queue's
85 bytes), `SND_BG_VOICE` (default 15), `SND_VOLUME` (63),
`PSG_CHECKSUM`; for the voices `PSGV_BANK` (their code, state and task),
`PSGV_FADE` (a byte taken off the sequencer's notes), `PSGV_ON_START()`
(default `vs_install()`), `PSGV_SUM_REGS`. `psg_place.h` says what each
means; the file is read by the assembler too, so only `#define`s (and C
declarations under `!__ASSEMBLER__`).

## Rules for the voices

- A voice that `snd_tone` or the queue (`SND_BG_VOICE`) plays on is
  best kept out of the voices: each would change the other's registers.
- The voices' state is in `PSGV_BANK`; call the voice routines from
  there, and map it before `psgv_task`.
- The checksum has the bytes C writes (`voice_start`, `voice_wave`),
  not the task's volume writes; `voice_level` checks those, frame by
  frame, as the example does.

## Files

| File | What |
|---|---|
| `psg.h`, `psg_place.h` | the API; the settings |
| `psg.c` | tones and the queue's C side (X16) |
| `psg_voices.c` | the voices' C side and state (X16) |
| `psg_vtask.S` | the voices' 60 Hz task, and `psgv_ev_note`, `psgv_ev_off` (X16) |
| `psg_int.h` | what `psg.c` and `psg_voices.c` share: VERA's PSG address, interrupts off and on |
| `psg_res.c` | the checksum, resident (X16) |
| `psg_task.S` | the queue's 60 Hz task (X16) |
| `psg_host.c` | the PC stand-in |
| `example/beep.c`, `example/sounds.h`, `example/tasks.s` | plays tones on every voice and prints their checksum, then queues three notes and watches the queue, then plays notes on the voices (every kind of envelope and wave) and prints a sum of their levels, frame by frame |
| `test/test_psg.c` | the same on a PC: both must print `example/tests/beep.expected` |
| `test.sh` | both (`make kit-test` in X16 Logo) |

Needs x16-kit/vsync on the X16.
