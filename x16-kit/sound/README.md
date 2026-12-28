# sound — the X16's PSG and FM, and the 60 Hz task dispatcher (the plan)

**Status (2026-12-28): the plan Tim chose** (three folders, psg before
fm, songs and the drum kit stay in Logo for now). Done, and X16 Logo
builds from them: x16-kit/vsync; x16-kit/psg (tones, the queue, the 16
voices) and x16-kit/fm (the ROM bridge, the note string, the queue, the
8 voices and the LFO). Both kinds of voice moved at once (step 2), as
one Logo task (voiceirq.s) played the song's notes on both: it is now
only Logo's songs and drum kit, calling the kits' `psgv_ev_note` and
`fmv_ev_note`, then their `psgv_task` and `fmv_task`. X16 Forth's
sound words (docs/FORTH.md) are built on them too, and give the same
sound checksum as Logo for the same sounds. This
is docs/MODULES.md item 7, the second of phase 3's modules (after
x16-kit/gfx): X16 Logo's sound, so that X16 Forth plays with the same
code. It is bigger than gfx (about 3,000 lines, most of them 6502
assembly running in an interrupt), so this proposes three folders and an
order.

## What X16 Logo had (before the move)

| Part | Files | Banks | Golden RAM |
|---|---|---|---|
| 60 Hz dispatcher | `x16/vsync.s` | 11, entry resident | $0455-$045A, $047C |
| PSG: tone, background queue (BGTONE) | `x16/sound.c`, `sndbank.c`, `sndirq.s` | 11 | $0400-$0454 |
| PSG voices: 16 with waves, pan, envelopes (NOTE ...) | `x16/voices.c`, `voiceirq.s` | 22 | (bank 22 data) |
| FM: the ROM's audio bank, PLAY, BGPLAY's queue | `x16/fm.s`, `sndbank.c`, `sndirq.s` | 11 | $0460-$046A, $04F0 |
| FM voices: 8 with ROM or own instruments, the LFO | `x16/voicefm.s`, `voiceirq.s`, `lfo.c` | 22 | |
| Songs, drum kit | `x16/songirq.s`, prims/song.c | 23 | $04A0-$04EF |
| Mouse sampling, turtle motion (tasks too) | `mouseirq.s`, `motion.s` | 11, 5 | $0470-$0490 |
| Host stand-ins | `host/hal_host.c` (C: the same stepping, logged, and the PSG-write checksum the golden tests compare) | | |

## Proposed modules

1. **x16-kit/vsync**: the dispatcher alone. Chains a handler in front of
   the KERNAL's, checks for VSYNC once, runs the program's tasks, puts
   the interrupted program's bank back. The rules for a task (cycle
   budget, registers, `vera_save`/`vera_restore`, talking to C through
   golden RAM) as now. The program lists its tasks (bank and entry) in
   its config. About 200 lines; useful to anyone with something to do
   every frame.
2. **x16-kit/psg**: PSG tones, the background queue, and the 16 voices
   with their envelopes, each a vsync task. Plus the host model (C)
   that steps the same voices and keeps the PSG-write checksum, so
   golden tests compare a program's sound on a PC and on the X16, as
   Logo's do now.
3. **x16-kit/fm**: the ROM's audio bank (with the zero page saving the
   ROM needs), PLAY's notation player, the FM queue, the 8 FM voices,
   own instruments and the LFO; its host model too.

Songs and the drum kit stay in Logo for now; Tim, 2026-12-28: to be
revisited, as games will be faster in Forth and should have them. What
would move: the song player (`songirq.s`: tempo, steps, patterns, FADE,
the beat count, and its host twin `song_tick`), the drum kit engine
(voiceirq.s's `ekit`, `ekrel`, and the kit's slots in x16/voices.c),
and the storing of patterns with the play, stop and mute calls from
prims/song.c; Logo's notation (reading its lists, SETDRUM's) would
stay Logo's. A fourth folder, x16-kit/song, on psg's and fm's voices:
its interface to them is already the kits' event entries and
`FMV_CLAIM`. Mouse sampling and
turtle motion stay Logo's tasks on the kit's dispatcher (the mouse may
join the turtle module later).

## Configuration

As gfx's `gfx_config.h`, with one for the assembly too: each program
supplies `x16kit_config.inc` (assembler, `.include`d by the kit's `.s`
files) and `x16kit_config.h` (C), giving each part's bank and its
golden-RAM addresses (each module needs a few dozen bytes the interrupt
and C both reach). X16 Logo's would keep today's banks and addresses
exactly, as gfx's did; Forth's its own.

## Order, and how it is checked

1. vsync; Logo builds from it (all tests, sound checksums, bank sizes,
   the benchmarks unchanged), then psg, then fm, each the same way.
2. Each folder gets its own test and example (an X16 program whose PSG
   writes or FM register writes give the same checksum as the host
   model).
3. Forth's sound words over them: `TONE`, `BGTONE`, `NOTE` and the voice
   words with Logo's names, then FM's `PLAY`, `INSTRUMENT` and the rest.

## Questions

- Three folders, or one `sound` with the dispatcher inside?
- psg before fm (Forth gets PSG sound soonest), or both together?
- Songs and drums: stay in Logo, or become a fourth module later?
  (Tim: revisit after Forth's sound words; games want them.)
