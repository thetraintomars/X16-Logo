# 14. Sound and songs

X16 Forth's own, with X16 Logo's names and voice numbers: voices 1 to
16 are the simple sound chip's, 17 to 24 the synthesizer's. A *pitch*
is in hertz (440 is the A orchestras tune to), or from MIDI. Times are
*ticks*, sixtieths of a second.

## Tones and tunes

### `TONE`
`TONE ( hz ticks -- )`
A square wave on voice 16; waits until it ends.

```forth
440 30 tone
```

### `BGTONE`
`BGTONE ( hz ticks -- )`
The same in the background (voice 15): Forth goes on at once, and
tones queue up. Hertz 0 is a rest.

### `PLAY` `BGPLAY`
`PLAY ( addr u -- )` · `BGPLAY ( addr u -- )`
A tune in the X16's music notation (BASIC's FMPLAY: note letters, `O`
octave, `L` length, `R` rest) on the synthesizer; BGPLAY in the
background.

```forth
s" o4 l8 c d e f g4" play
```

### `INSTRUMENT`
`INSTRUMENT ( n -- )`
PLAY's sound: one of the synthesizer's 162 (0 a piano, 40 a violin,
73 a flute).

### `QUIET` `SOUND?`
`QUIET ( -- )` · `SOUND? ( -- flag )`
Stop every sound; is anything still sounding (songs too)?

```forth
262 60 bgtone sound? .  quiet sound? .
```
```text
-1 0
```

## Notes on voices

### `MIDI`
`MIDI ( n -- pitch )`
A MIDI note number as a pitch: 60 is middle C, each one up a semitone.

### `NOTE`
`NOTE ( voice pitch ticks -- )`
Plays a note on a voice, without waiting: notes on different voices
sound together.

```forth
: chord ( -- )
  1 60 midi 60 note  2 64 midi 60 note  3 67 midi 60 note ;
chord
```

### `NOTEON` `NOTEOFF`
`NOTEON ( voice pitch -- )` · `NOTEOFF ( voice -- )`
Start a note that goes on until NOTEOFF.

### `VOICE?` `VOICE-LEVEL`
`VOICE? ( voice -- flag )` · `VOICE-LEVEL ( voice -- n )`
Is a voice sounding; how loud it is now (0 to 63), as its envelope
goes.

```forth
5 440 noteon 5 voice? .  5 noteoff
```
```text
-1
```

## Changing a voice

### `SETWAVE`
`SETWAVE ( voice wave -- )`
A simple voice's wave: 0 square, 1 triangle, 2 saw, 3 noise.

### `SETPULSE` `SETVOLUME` `SETPAN`
`SETPULSE ( voice n -- )` · `SETVOLUME ( voice n -- )` · `SETPAN ( voice side -- )`
A square wave's width (0 to 63, 63 even); how loud (0 to 63); which
side: 1 left, 2 right, 3 both.

### `SETENVELOPE`
`SETENVELOPE ( voice attack decay sustain release -- )`
How a note starts and fades: attack, decay and release in ticks,
sustain the level it holds (0 to 63).

### `SETINSTRUMENT` `SETPATCH`
`SETINSTRUMENT ( voice n -- )` · `SETPATCH ( voice addr -- )`
A synthesizer voice's instrument, by number; or from 26 bytes in the
ROM's patch format.

### `SETWOBBLE` `SETVIBRATO` `SETTREMOLO`
`SETWOBBLE ( speed wave -- )` · `SETVIBRATO ( voice depth -- )` · `SETTREMOLO ( voice depth -- )`
The synthesizer's wobble (its speed, and wave 0 saw, 1 square, 2
triangle, 3 random), and how much a voice's pitch or loudness follows
it.

## Songs

A *pattern* is a few bars for several voices; a *song* plays patterns
by name, in the background.

### `PATTERN` `END-PATTERN`
`PATTERN name ( -- )` · `END-PATTERN ( -- )`
Start a pattern (or one replacing it); keep it.

### `TRACK:` `KIT`
`TRACK: steps ... ( voice -- )` · `KIT ( -- 25 )`
A voice's track: the rest of the line is its steps, each a quarter of a
beat: a note name (`c4`, `g+4` for G sharp, `b-3` for B flat), `-` to
hold, `.` silence; `/40` after a note makes it softer (0 to 63). KIT
is the drum kit's track, its steps drum names (`kick`, `snare`, `hat`
...) joined by `+`.

```forth
pattern verse
1 track: c4 - e4 - g4 - e4 -
kit track: kick . hat . snare . hat .
end-pattern
```

### `PLAYSONG` `LOOPSONG` `STOPSONG` `SONG?`
`PLAYSONG ( addr u -- )` · `LOOPSONG ( addr u -- )` · `STOPSONG ( -- )` · `SONG? ( -- flag )`
Play the patterns named in the string, once or over and over; stop;
is a song playing?

```forth
s" verse verse" loopsong song? .  stopsong song? .
```
```text
-1 0
```

### `SETTEMPO`
`SETTEMPO ( bpm -- )`
The song's speed, in beats a minute.

### `MUTE` `UNMUTE`
`MUTE ( voice -- )` · `UNMUTE ( voice -- )`
Silence a track while the song goes on (KIT too); bring it back.

### `NEXTPATTERN` `CURRENTPATTERN` `BEATNUMBER`
`NEXTPATTERN ( -- )` · `CURRENTPATTERN ( -- addr u )` · `BEATNUMBER ( -- n )`
Go on to the next pattern now; the name of the one playing; the beat
it is on.

### `FADE`
`FADE ( ticks -- )`
Fades the song out over that long, then stops it.

### `ERASEPATTERN` `ERASEPATTERNS`
`ERASEPATTERN name ( -- )` · `ERASEPATTERNS ( -- )`
Forget a pattern; forget them all.

### `DRUM` `SETDRUM`
`DRUM name ( -- n )` · `SETDRUM ( drum voice pitch -- )`
A drum's number (25 to 87); make that drum play a voice of your own at
a pitch (voice 0: the ROM's drum again).

```forth
drum snare .
```
