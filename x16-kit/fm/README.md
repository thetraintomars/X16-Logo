# fm — the YM2151 (FM) for the Commander X16, through the ROM

The X16's FM chip through the ROM's audio bank: play a note string in
X16 BASIC's FMPLAY notation, load one of the ROM's 163 instruments, let
a note go; a background queue of notes (YM2151 key codes) that a 60 Hz
task plays while the program runs on (on x16-kit/vsync); and eight
voices, each with an instrument (the ROM's or the program's own), a
volume and speakers, their notes timed by another 60 Hz task, and the
LFO's wobbles. From X16 Logo (PLAY, BGPLAY, NOTE's voices 17-24), which builds from this folder (its settings:
`../../src/fm_config.h`), as X16 Forth does (`../../forth/src/fm_config.h`). On a PC, `fm_host.c` stands in: nothing is
played, but each call can be logged, the queue is played and the voices
timed a tick at a time, and the voices' notes and LFO settings go into
x16-kit/psg's checksum as the X16's do.

**Status (2026-12-28):** done: the ROM bridge, the note string, the
queue, and the voices (from Logo's `src/hal/x16/voicefm.s`, `voices.c`,
`lfo.c`, `voiceirq.s`). Logo's songs and drum kit stay Logo's for now,
playing on these voices through `fmv_ev_note` and borrowing channels
through `FMV_CLAIM` (`../sound/README.md`).

## The API (fm.h)

| | |
|---|---|
| `fm_text()` | the note string's buffer (`FM_TEXT_MAX` = 255 characters, and 256 bytes more) |
| `fm_play_text(channel, len)` | play len characters of it on the channel (0-7); returns when played, or on the STOP key |
| `fm_patch(channel, patch)` | load ROM instrument 0-162 onto the channel (its own wobble off) |
| `fm_release(channel)` | let the note go |
| `fm_bg_add(kc, ticks)` | queue a key code (`FM_REST`: a rest) for ticks 60ths; false if full (128); installs the dispatcher the first time |
| `fm_bg_busy()`, `fm_bg_patch(patch)`, `fm_bg_quiet()` | the queue: playing?; its instrument; empty it and let its note go |
| `fm_bg_text(t, len, room)` | a note string (PLAY's notation, in capitals) read into the queue's notes, for playing in the background (Logo's and Forth's BGPLAY); calls the program's `room()` when the queue is full, which waits and returns true, or false to give up |
| `fm_task()`, `fm_task_reset()` | the queue's 60 Hz task, for the program's `vs_tasks` (with `FM_BANK` mapped) and `vs_tasks_reset` |
| `fmv_instrument(ch, patch)`, `fmv_own_load(ch)` | voice ch's instrument: a ROM one, or `fmv_own` (26 bytes, the ROM's patch format) |
| `fmv_volume(ch, v)`, `fmv_pan(ch, pan)` | 0-63; `VOICE_LEFT` ($40), `VOICE_RIGHT` ($80) or both |
| `fmv_start(ch, midi, frac, ticks)`, `fmv_release(ch)` | MIDI note 13-108 plus frac 64ths of a semitone, let go after ticks 60ths (0: held); let it go now |
| `fmv_busy(ch)`, `fmv_level(ch)`, `fmv_any()`, `fmv_quiet()` | held?; its volume; any?; every note let go |
| `fmv_lfo(op, a, b)` | `FMV_WOBBLE` speed (0-52 a second) and wave; `FMV_VIBRATO`, `FMV_TREMOLO` a channel's depth |
| `fmv_read_levels(ch)` | the instrument's levels read again, after `fm_patch` or PLAY loaded one there |
| `fmv_task()` | the voices' 60 Hz task, for `vs_tasks` (with `FMV_BANK` mapped) |
| `fmv_ev_note`, `fmv_ev_off`, `fmv_set`, `fv_put` | from a program's own task, in assembly (the interrupt can't call the ROM): a note, let go, a note's attenuation, a register (Logo's songs and drum kit) |
| `fm_host_tick()`, `fmv_host_tick()`, `fm_host_trace` | on a PC: one tick of the queue, of the voices; a log of each call |
| `fmv_host_note`, `fmv_host_off`, `fmv_host_set` | on a PC: `fmv_ev_note`, `fmv_ev_off`, `fmv_set` |

## Settings (fm_config.h, optional)

`FM_BANK` (the code's and the queue's bank; resident if not set),
`FM_TASK_SECTION`, `FM_ZP_SAVE` (11 bytes of low RAM saved around ROM
calls), `FM_TEXT` (a low-RAM address for the note string, else reserved
in `.bss`), `FM_BG_CHANNEL` (default 7), `FM_UDIV16` (the program's own
16-bit divide, for `fm_bg_text`); for the voices `FMV_BANK`
(their code, state and task), `FMV_FADE` (a byte added to the
sequencer's notes' attenuation), `FMV_ON_START()` (default
`vs_install()`), `FMV_CLAIM(ch)` (a hook before the program uses a
channel its own task may have borrowed), `FMV_NO_LFO`, `FM_CHECKSUM`.
`fm_place.h` says what each means; the file is read by the assembler
too, so only `#define`s (and C declarations under `!__ASSEMBLER__`).

## Rules for the voices

- The queue's channel (`FM_BG_CHANNEL`) and any channel the program
  plays note strings on are best kept out of the voices.
- The voices' ROM calls need `FMV_BANK` mapped (the ROM reads
  `fmv_own` from the RAM bank it was called with); call the voice
  routines from there.
- The voices' instruments' own wobble is turned off as they load: only
  `fmv_lfo` makes them wobble.

## Files

| File | What |
|---|---|
| `fm.h`, `fm_place.h` | the API; the settings |
| `fm.c` | the queue's C side and the note string's buffer (X16) |
| `fm_bgtext.c` | PLAY's notation read into the queue's notes (X16 and PC) |
| `fm_rom.S` | the ROM calls, saving the zero page the ROM uses (X16) |
| `fm_task.S` | the queue's 60 Hz task (X16) |
| `fmv.c`, `fmv_lfo.c` | the voices' C side and state; the LFO (X16) |
| `fmv_rom.S` | the voices' ROM calls (X16) |
| `fmv_task.S` | the voices' 60 Hz task, and the entries for a program's own task (X16) |
| `fm_host.c` | the PC stand-in |
| `example/tune.c`, `example/tune.h`, `example/tasks.s` | plays a few notes through the ROM's player, then queues three and watches the queue, then plays the voices (ROM and own instruments, volumes, pan, the LFO) and prints their checksum and a sum of their levels, frame by frame |
| `test/test_fm.c` | the same on a PC: both must print `example/tests/tune.expected` |
| `test.sh` | both (`make kit-test` in X16 Logo) |

Needs x16-kit/vsync on the X16.
