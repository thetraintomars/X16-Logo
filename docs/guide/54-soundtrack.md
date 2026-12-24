# 54. A soundtrack, and what's coming

This chapter puts part 6 together into the sound for a small game:
title music, music for playing that gets busier, effects, and a "game
over" that fades. Then it looks ahead at two things that aren't in
X16 Logo yet: MIDI, for playing real keyboards and synthesisers, and
music files made in other trackers.

## A plan

Every soundtrack starts with a plan of voices, as in chapter 53:

| Voices | Used for |
|---|---|
| 1 | hi-hat (noise) |
| 2 | kick drum (triangle) |
| 3 | a buzzy counter-tune (square), added when things get tense |
| 17 | the tune (FM vibraphone) |
| 18 | the bass (FM bass guitar) |
| 5 and 6 | effects on the PSG |
| 15 | sliding effects with BGTONE |

And a list of the music the game needs:

| Pattern | When |
|---|---|
| `title` | on the title screen, looping |
| `play` | while playing, looping, with the counter-tune muted at first |
| `over` | once, when the game ends |

## The sounds

```logo
to sound.setup
erasepatterns
foreach [17 18] [settremolo ? 0 setvibrato ? 0]
setwave 1 "noise
setenvelope 1 [0 4 0 2]
setvolume 1 40
setwave 2 "triangle
setenvelope 2 [0 8 0 4]
setwave 3 "square
setpulse 3 20
setvolume 3 30
setenvelope 3 [0 6 30 4]
setinstrument 17 11
setinstrument 18 33
setvolume 18 52
setwave 5 "noise
setenvelope 5 [0 40 0 30]
setwave 6 "square
setenvelope 6 [0 6 0 4]
music.patterns
end
```

The first two lines clear away whatever ran before: other programs'
patterns, which would take the room this one needs (chapter 51), and
any wobble left on the FM voices (chapter 48). Everything else the
soundtrack relies on is set here too, so it sounds the same however
the X16 has been used since it was turned on.

## The music

```logo
to music.patterns
pattern "title [[17 c5 - g4 - e4 - g4 - a4 - - - g4 - - -]
                [18 c2 - - - - - - - f1 - - - g1 - - -]
                [2  c2 . . . . . . . c2 . . . . . . .]]
pattern "play [[17 e4 g4 c5 g4 e4 g4 c5 g4 f4 a4 c5 a4 g4 b4 d5 b4]
               [18 c2 . c2 . c2 . c2 . f1 . f1 . g1 . g1 .]
               [1  c7 . [c7 30] . c7 . [c7 30] . c7 . [c7 30] . c7 . [c7 30] .]
               [2  c2 . . . c2 . . . c2 . . . c2 . . .]
               [3  c6 . . . . . e6 . . . . . d6 . . .]]
pattern "over [[17 g4 - - - f4 - - - e4 - - - c4 - - - - - - - - - - -]
               [18 g1 - - - - - - - - - - - c1 - - - - - - - - - - -]]
end
```

## Effects

```logo
to coin.sound
bgtone 988 4
bgtone 1319 12
end

to hurt.sound
note 5 "c3 1
end

to step.sound
if voicep 6 [stop]
note 6 "c6 2
end
```

## The game's moments

Each moment of the game is a procedure that changes the music:

```logo
to title.screen
mute 3
settempo 100
loopsong [title]
end

to start.game
loopsong [play]
end

to getting.tense
unmute 3
settempo 130
end

to game.over
playsong [over]
end

to back.to.title
fade 60
title.screen
end
```

Each one waits for the bar to end before the music changes, as
chapter 52 showed, so the changes always land on the beat.
`back.to.title` fades the game's music, and the title music starts
once the fade has ended.

Try the moments one at a time, as the game would:

```logo
sound.setup
title.screen
wait 120
start.game
wait 150
coin.sound
wait 60
getting.tense
step.sound
wait 120
hurt.sound
game.over
wait 300
back.to.title
wait 120
stopsong
```

A real game calls these from its own procedures: `start.game` when a
key is pressed on the title screen, `coin.sound` when the player
touches a coin, and so on. Part 7 builds some games to put them in.

## A longer piece

Three programs play whole pieces with the built-in tracker: two in the
`examples` folder and one in `demos`. Load one, such as
`load "demos/holynight.lg`, and type the procedure's name to hear it:

| File | Start it with | What it plays |
|---|---|---|
| `examples/songdemo.lg` | `demo` | a short tune with a bass, a counter-tune and hi-hats |
| `examples/kitdemo.lg` | `demo` | a rock beat on the drum kit, with a fill |
| `demos/holynight.lg` | `holy.night` | Adolphe Adam's "O Holy Night" (1847), with timpani |

`holynight.lg` is longer than the 2 KB the patterns share. It plays
its verse, and while the verse's last pattern plays, a `when [beat]`
handler writes the chorus over the verse's patterns and queues it with
`playsong`, which starts it as soon as the verse ends. Its comments
explain how; it's a way to fit any long song in.

## Coming later: MIDI

> **Not built yet.** Everything in this section is planned, not
> finished. The commands below don't exist in X16 Logo yet, and typing
> them gives "I don't know how to". They're here so you can see what's
> coming, and the details may still change before they're built.

**MIDI** is how electronic keyboards, synthesisers and drum machines
talk to each other and to computers. A MIDI cable carries messages
such as "start note 60 on channel 1, this loud" and "stop note 60".
The X16 can have a MIDI card, and X16 Logo will have simple commands
for it:

| Command | What it will do |
|---|---|
| `MIDINOTE channel note velocity` | start a note on a MIDI instrument; channel 1 to 16, note 0 to 127 (60 is middle C), velocity (how hard it's played) 1 to 127 |
| `MIDIOFF channel note` | stop that note |
| `MIDIPROGRAM channel n` | choose the instrument the channel plays |
| `MIDICC channel controller value` | change a controller, such as the mod wheel or the volume |
| `MIDISEND [bytes]` | send any MIDI message, as numbers, for anything else |
| `MIDIP` | TRUE if a message has arrived from a keyboard and is waiting |
| `MIDIREAD` | the next message that arrived, as a list such as `[note 1 60 100]` |
| `WHEN [midi] [...]` | run instructions each time a message arrives |

Something like this will play a C major chord on a synthesiser plugged
into the X16:

```logo norun
midiprogram 1 1
foreach [60 64 67] [midinote 1 ? 100]
wait 60
foreach [60 64 67] [midioff 1 ?]
```

And this will turn the X16 into a sound module, playing each key
pressed on a MIDI keyboard on an FM voice. A MIDI note number is a
semitone count, with 69 for the A at 440 hertz, so `midi.hz` turns one
into hertz for `note`, rounded, since `note` takes whole hertz. That
part works today:

```logo
to midi.hz :n
output round 440 * power 2 (:n - 69) / 12
end
```

```logo
note 17 midi.hz 60 30
print midi.hz 60
```

```text
262
```

The rest waits for the MIDI commands:

```logo norun
to play.midi :message
if equalp first :message "note [noteon 17 midi.hz item 3 :message]
if equalp first :message "off [noteoff 17]
end

when [midi] [play.midi midiread]
```

MIDI channels will also be a third kind of voice beside the PSG and
FM voices, so a `pattern` can have tracks that play on a synthesiser
or drum machine. A drum machine counts in quarter beats too, so the
patterns from chapter 51 will line up with it. A kit track's drums already
have the numbers drum machines use (`drum36` is the kick), so a kit
will play on one as it is.

## Coming later: music files

Many X16 musicians write songs in trackers such as Furnace, which can
save them as **ZSM** files: the X16's own format for music. Playing
ZSM files from Logo is planned for after the first public release of
X16 Logo. Until then, songs are written as patterns, as in this part
of the guide.

## Things to try

- Add a `level.up` moment that plays a short pattern once, then goes
  back to the game music.
- Give the game music a second pattern, and loop `[play play play2]`.
- Make `getting.tense` raise the tempo a little more each time it's
  called.
- Mute the bass on the title screen and bring it in when a key is
  pressed.
- Compose a soundtrack of your own, starting with the plan of voices.
