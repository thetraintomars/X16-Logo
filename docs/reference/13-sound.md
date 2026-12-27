# 13. Sound

Notes, voices, instruments and songs that play in the background.
Voices 1 to 16 are the PSG (square, triangle, saw and noise waves);
17 to 24 are FM instruments. A pitch is a note name such as `"c4`,
`"f+3` (sharp) or `"b-5` (flat), or a number of hertz.

## Simple sounds

### TONE
`TONE hertz 60ths`
Plays a square wave on voice 16 and waits until it ends.

```logo
tone 440 30
```

### BGTONE
`BGTONE hertz 60ths`
Queues a note on voice 15 that plays while the program carries on.
A hertz of 0 is a rest.

```logo
bgtone 523 15
bgtone 0 15
bgtone 659 15
```

### PLAY
`PLAY [tune]`
Plays a tune on FM voice 24 in X16 BASIC FMPLAY notation, and waits
until it ends.

```logo
play [t120 o4 l8 c d e f g2]
```

### BGPLAY
`BGPLAY [tune]`
PLAY's notation, played on voice 23 in the background.

```logo
bgplay [o5 l4 c e g]
```

### INSTRUMENT
`INSTRUMENT n` · `INSTRUMENT [26 numbers]`
The instrument for PLAY and BGPLAY: a ROM one, 0 to 162, or one of
your own, as SETINSTRUMENT takes. Without it they play the piano.

```logo
instrument 73
play [t120 o5 l4 c d e]
```

### QUIET
`QUIET`
Stops every sound and song.

### SOUNDP, SOUND?
`SOUNDP`
TRUE while any sound is playing: BGTONE's and BGPLAY's notes, a
note on a voice (its release too), or a song. After QUIET, FALSE.

```logo
quiet
print soundp
```
```text
false
```

## Voices

The voices, and the wobble, songs and drums after them, are the
`sound` module: LOGO.CFG (section 14) can leave them out.

### NOTE
`NOTE voice pitch 60ths`
Plays a note on a voice, in the background, through its envelope.

```logo
note 1 "c4 30
note 2 "e4 30
note 3 "g4 30
```

### NOTEON, NOTEOFF
`NOTEON voice pitch` · `NOTEOFF voice`
Start a note and hold it until NOTEOFF.

```logo
noteon 17 "a3
wait 60
noteoff 17
```

### VOICEP, VOICE?
`VOICEP voice`
TRUE while the voice is sounding.

### SETWAVE
`SETWAVE voice wave`
A PSG voice's wave: `"square`, `"triangle`, `"saw` or `"noise`.

```logo
setwave 2 "triangle
note 2 "c3 60
```

### SETPULSE
`SETPULSE voice width`
How wide a square wave's pulse is, 0 to 63. 63 is an even square;
small numbers sound thin.

### SETVOLUME
`SETVOLUME voice volume`
0 (silent) to 63 (loudest).

### SETPAN
`SETPAN voice side`
`"left`, `"right` or `"both`.

### SETENVELOPE
`SETENVELOPE voice [attack decay sustain release]`
How a PSG note rises and dies away. Attack, decay and release are
in 60ths; sustain is a volume, 0 to 63. All four are whole numbers
written plainly, as `30`: not `30.0`, `$1E` or `%11110`.

```logo
setenvelope 1 [2 10 30 40]
note 1 "g4 30
```

### SETINSTRUMENT
`SETINSTRUMENT voice n` · `SETINSTRUMENT voice [26 numbers]`
Gives an FM voice a ROM instrument, 0 to 162: 0 piano, 40 violin,
48 strings, 73 flute. 128 and above are drums.

```logo
setinstrument 17 73
note 17 "e5 60
```

A list of 26 numbers, each 0 to 255, is an instrument of your own,
in the ROM's patch format: the YM2151's registers $20 (feedback and
algorithm) and $38 (wobble), then $40 to $F8 for the four operators
M1 M2 C1 C2 in turn. This is the ROM's flute, number 73:

```logo
make "p [204 80 49 49 49 49 41 32
  9 14 31 31 13 18 5 4 4 3 1 3 1 0
  50 70 73 119]
setinstrument 17 :p
note 17 "e5 60
```

PATCHFILE reads one from a file of them, and INSTRUMENT takes one
for PLAY and BGPLAY. As with the ROM's, Logo's SETVOLUME, SETPAN and
SETVIBRATO win over the instrument's own.

### PATCHFILE
`PATCHFILE "file n`
Instrument n of a patch file, counting from 0, as a list for
SETINSTRUMENT. tools/fmpatches.py makes a patch file from an FM bank
(WOPN or OPM files, which music trackers and banks for other Yamaha
chips use). Banks have licences of their own: check before you share
one. (Library.)

```logo norun
setinstrument 17 patchfile "gm.pat 73
note 17 "e5 60
```

### PATCHNAME
`PATCHNAME "file n`
The name of instrument n of a patch file, as a list. (Library.)

```logo norun
repeat 10 [show patchname "gm.pat ~
  repcount - 1]
```

## Wobble

The FM chip has one LFO that every FM voice shares. The PSG has none.

### SETWOBBLE
`SETWOBBLE speed` · `(SETWOBBLE speed wave)`
The LFO's speed, 0 to 52 wobbles a second, and its wave:
`"triangle`, `"saw`, `"square` or `"random`. Plain SETWOBBLE
keeps the wave set before.

```logo
(setwobble 6 "triangle)
```

### SETVIBRATO
`SETVIBRATO voice depth`
An FM voice's pitch wobble, 0 (none) to 7.

```logo
setvibrato 17 3
```

### SETTREMOLO
`SETTREMOLO voice depth`
An FM voice's volume wobble, 0 (none) to 3.

## Songs

A pattern is a list of tracks: a voice number, then steps. Each
step is a quarter of a beat: a pitch, `-` to hold the note, `.` for
silence, or `[pitch volume]` for a softer note.

### PATTERN
`PATTERN "name [[voice steps ...] ...]`
Makes or replaces a pattern, up to 8 tracks.

```logo
pattern "tune [
  [1 c4 - e4 - g4 - - - ]
  [2 c3 - - - g2 - - - ]
]
```

### PLAYSONG, LOOPSONG
`PLAYSONG [patterns]` · `LOOPSONG [patterns]`
Play the patterns in order in the background, once or over and
over.

```logo
pattern "a [[1 c4 - e4 - g4 - - .]]
playsong [a]
```

### STOPSONG
`STOPSONG`
Stops the song.

### SONGP, SONG?
`SONGP`
TRUE while a song is playing.

```logo
stopsong
print songp
```
```text
false
```

### SETTEMPO
`SETTEMPO bpm`
The song's speed in beats a minute. Works while it plays.

### MUTE, UNMUTE
`MUTE voice` · `UNMUTE voice`
Silence a track and bring it back. `mute "kit` mutes the drums.

### NEXTPATTERN
`NEXTPATTERN`
Moves on to the next pattern at the next beat.

### CURRENTPATTERN, BEATNUMBER
`CURRENTPATTERN` · `BEATNUMBER`
The pattern playing and the beat in it; `[]` and 0 when none plays.

### FADE
`FADE 60ths`
Fades the song out over that time, then stops it.

```logo
fade 120
```

### ERASEPATTERN, ERASEPATTERNS
`ERASEPATTERN "name` · `ERASEPATTERNS`
Free a pattern's room, or every pattern's. Patterns stay through
LOAD, so a program with songs should start with ERASEPATTERNS.

```logo
erasepatterns
```

## Drums

### kit
`[kit step ...]`
A pattern track of drums by name: kick, snare, rim, clap, hat,
pedalhat, openhat, crash, ride, splash, tom1 to tom6, cowbell,
tambourine, shaker, bongo, conga, woodblock, claves, triangle, or
`drum25` to `drum87`. `[kick hat]` plays two at once.

```logo
pattern "beat [
  [kit kick . hat . snare . hat . ]
]
loopsong [beat]
```

### SETDRUM
`SETDRUM drum voice pitch` · `(SETDRUM drum)`
Plays a drum on a voice of your own instead, such as a PSG noise
voice. With just the drum, it goes back to the ROM's.

```logo
setwave 5 "noise
setenvelope 5 [0 4 0 2]
setdrum "hat 5 "c6
```
