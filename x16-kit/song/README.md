# song — songs and a drum kit for the Commander X16

Patterns of steps played in the background by a 60 Hz task (on
x16-kit/vsync), on x16-kit/psg's and x16-kit/fm's voices, with a drum
kit: General MIDI drums played as the ROM's FM drums, or on any voice.
From X16 Logo (PATTERN, PLAYSONG, LOOPSONG, SETDRUM, FADE ...), which
builds from this folder (its settings: `../../src/song_config.h`), as X16
Forth does (`../../forth/src/song_config.h`, its PATTERN ... TRACK: ...
END-PATTERN words). The
notation is the program's: Logo reads its lists, and hands the steps to
this module through `song_begin`, `song_voice`, `song_step`, `song_end`.
On a PC, `song_host.c` plays them a frame at a time with the same steps,
so a program's golden tests compare its songs on a PC and on the X16.

**Status (2026-12-28):** done; X16 Logo builds from it with every test as
before, and X16 Forth's song words are built on it. Tim chose to move it
(games will be faster in Forth and should have songs).

## What a pattern is

Up to 8 tracks, each a voice and the same number of steps (1-255); a
step is a quarter of a beat. A step is a note (two bytes: a PSG voice's
frequency word; an FM voice's key code, then its key fraction register +
1; a drum's number, 25-87, then 1), a hold (`$FF $FF`: the note goes
on) or a rest (`0 0`: let go). In a wide pattern each step also has `d`,
how much quieter than the voice's volume (63 - the step's volume). A kit
track is on voice `SONG_KIT_V` (24): as many tracks as the most drums a
step hits. Up to 16 patterns with names of up to 15 characters, in a
store of `SONG_STORE_SIZE` bytes.

Playing: a song is a list of up to 32 patterns, once or over and over.
At a pattern's end the voices the next doesn't use are let go; one it
uses carries on, so a hold at its start holds the note across. A tempo
(20-300 beats a minute, 120 at first), mute for each track, a fade, and
a skip to the next pattern at the next beat. The drum kit: a drum given a
voice (`song_drum_map`) plays as that voice's note; any other is the
ROM's FM drum, copied out of the ROM when the patterns need it
(`song_drums`) and loaded by the task onto a free FM channel of 0-5, the
ones the song's tracks don't use (`song_pool`).

## The API (song.h)

| | |
|---|---|
| `song_begin(name, n, ntr, steps, wide, need)` | a new pattern (or one replacing that name): `SONG_OK`, or `SONG_E_ROOM`, `SONG_E_PATTERNS`, `SONG_E_DRUMS` |
| `song_voice(t, v)`, `song_step(t, lo, hi, d)`, `song_end()` | then each track's voice and its steps in order (tracks may take turns), and it is stored |
| `song_find(name, n)`, `song_name(p)`, `song_erase(p)` | a pattern by name (`SONG_NONE` if none); its name; out (`SONG_NONE`: all) |
| `song_pool(list, n)`, `song_levels()`, `song_play(list, n, loop)` | play a song: the kit's channels, the FM instruments' levels, then play (after the pattern playing, if a song plays) |
| `song_stop()`, `song_tempo(bpm)`, `song_mute(v, on)`, `song_next()`, `song_fade(t)` | |
| `song_current()`, `song_beat()`, `sg_on`, `sg_beats` | the pattern playing and its beat; playing?; beats so far |
| `song_drum(name, n)` | a drum by name (kick snare hat ... drum25-drum87), or 0 |
| `song_drums()`, `song_drum_map(g, v, lo, hi)` | the ROM drums the patterns need copied (false: more than 10); drum g on a voice (v `SONG_NONE`: the ROM's again) |
| `song_kit_back(ch)` | for x16-kit/fm's `FMV_CLAIM`: a channel the kit borrowed given its instrument back |
| `song_task()`, `song_events()` | the 60 Hz tasks: the song (with `SONG_BANK` mapped), then its notes on the voices (with `SONG_KIT_BANK` mapped), before `psgv_task` and `fmv_task` |
| `song_host_tick()`, `song_host_trace` | on a PC: a frame of both; a trace of the kit's drums |

## Settings (song_config.h, optional)

`SONG_BANK` (the player, its task and the store), `SONG_KIT_BANK` (the
drum kit and the mailbox's reader: x16-kit/psg's and fm's voices' bank;
default `SONG_BANK`), `SONG_STATE` (a low-RAM address for the 80 bytes
both banks read: `sg_on`, the mailbox ...), `SONG_STORE` and
`SONG_STORE_SIZE` (the store: a symbol and its size, else an array of
4096), `SONG_NAMES_BANK` (the drums' names, default `SONG_BANK`),
`SONG_BEAT_FLAG` (a byte set at each beat), `SONG_ON_START()`
(default `vs_install()`), `SONG_UDIV16`. `song_place.h` says what each
means; the file is read by the assembler too, so only `#define`s (and C
declarations under `!__ASSEMBLER__`). A program with the kit also names
`song_kit_back` as x16-kit/fm's `FMV_CLAIM`, and the song's fade,
`sg_fade`, as `PSGV_FADE` and `FMV_FADE`.

## Files

| File | What |
|---|---|
| `song.h`, `song_place.h` | the API; the settings |
| `song.c` | the patterns' store and the play calls (X16 and PC; on a PC the player too) |
| `song_task.S` | the player's 60 Hz task (X16) |
| `song_kit.c` | the drum kit's C side (X16 and PC) |
| `song_drums.c` | the drums' names (X16 and PC; `SONG_NAMES_BANK`) |
| `song_events.S` | the mailbox's notes played, and the drum kit's (X16) |
| `song_host.c` | the PC stand-in for both tasks |
| `example/play.c`, `example/tunes.h`, `example/tasks.s` | two patterns (PSG and FM notes with volumes, a drum kit with a drum on a voice and a ROM drum), played, and every voice's level summed frame by frame |
| `test/test_song.c` | the same on a PC: both must print `example/tests/play.expected` |
| `test.sh` | both (`make kit-test` in X16 Logo) |

Needs x16-kit/vsync, x16-kit/psg (with its voices) and x16-kit/fm (with
its voices) on the X16.
