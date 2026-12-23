# 53. Sound effects with music

A game has music, and it has sound effects: a jump, a coin, a crash.
Both need voices, and there are only so many. This chapter plans which
voice does what, makes some effects, and lets an effect borrow a voice
from the music for a moment.

## Sharing the voices

Here are all 24 voices again, with who usually has them:

| Voices | Usually for |
|---|---|
| 1 to 14 | PSG: your songs, notes and effects |
| 15 | BGTONE |
| 16 | TONE |
| 17 to 22 | FM: your songs, notes and effects |
| 23 | BGPLAY |
| 24 | PLAY |

A good plan for a game is to give the song some voices and keep the
rest for effects. For example:

| Voices | Plan |
|---|---|
| 1 to 4 | the song's drums and PSG parts |
| 5 to 8 | effects on the PSG |
| 17 to 20 | the song's tune, chords and bass |
| 21 and 22 | effects on the FM chip |
| 15 | quick effects with BGTONE |

Writing the plan down at the top of a program saves a lot of puzzling
over sounds that cut each other off.

## Some effects

Effects are short, and most don't need a tune: a single note with the
right envelope, or a few notes very fast. Put each on a voice of its
own:

```logo
to effects.setup
setwave 5 "noise
setenvelope 5 [0 40 0 30]
setwave 6 "square
setenvelope 6 [0 6 0 4]
setinstrument 21 127
end

to crash
note 5 "c3 1
end

to blip
note 6 "c6 2
end

to bang
note 21 "c3 10
end
```

```logo
effects.setup
crash wait 60
blip wait 30
bang
```

`crash` is a long, low hiss on the noise wave, `blip` a click, and
`bang` the FM chip's gunshot, instrument 127.

## Effects that move

Many effects are a pitch that slides: a jump goes up, a fall goes
down, a power-up sweeps up and up. On one voice that's a few notes in
quick succession, but `note` after `note` with waits keeps Logo busy
in the meantime. BGTONE is better here: it lines the notes up and
plays them in the background, so the game goes on:

```logo
to jump.sound
repeat 8 [bgtone 300 + repcount * 60 1]
end

to coin.sound
bgtone 988 4
bgtone 1319 12
end

to fall.sound
repeat 12 [bgtone 900 - repcount * 60 2]
end
```

```logo
jump.sound wait 30
coin.sound wait 30
fall.sound
```

BGTONE has voice 15 to itself, so these never cut into the song.
Up to 15 notes can wait in its line. For an effect that slides on an
FM voice, notes in hertz work as well, since the FM chip tunes them
finely:

```logo
to siren
repeat 2 [
  repeat 20 [note 22 400 + repcount * 20 3 wait 1]
  repeat 20 [note 22 800 - repcount * 20 3 wait 1]
]
end
```

```logo
setinstrument 22 80
siren
```

## Borrowing a voice from the song

Sometimes an effect wants a voice the song is using. A big explosion
might use the song's noise voice, or every voice is already playing a
part. If the effect simply plays on that voice, the song's next note
there cuts it off.

`mute` from chapter 52 solves this. A muted voice drops out of the
song, while the song stays in time, and a `note` on it plays as
normal. Mute it, play the effect, and unmute it when the effect is
done:

```logo
to big.crash
mute 3
setenvelope 3 [0 60 0 40]
note 3 "c2 1
wait 100
setenvelope 3 [0 4 0 2]
unmute 3
end
```

This uses chapter 52's `music.setup`, where voice 3 is the hi-hat:

```logo norun
music.setup
loopsong [busy]
big.crash
```

The hi-hat stops, the crash rings out, then the hi-hat comes back in
on the beat. The envelope has to go back too, because the song uses
it. A voice stays muted until it's unmuted, even through `stopsong`
and `quiet`.

## Which sound matters most

When there are more sounds than voices, a game has to decide which
one wins. That's called **priority**. Some simple rules work well:

- **An important sound gets a voice of its own** that nothing else
  uses, such as the player getting hurt.
- **A sound that happens all the time**, such as footsteps, goes on a
  shared voice, so a new one cuts the old one off. That's usually what
  you want: only the latest footstep matters.
- **A long sound shouldn't be cut off by a short one.** Before playing
  a minor effect, `voicep` can check whether the voice is still busy,
  and skip it:

```logo
to small.blip
if voicep 6 [stop]
blip
end
```

- **The music is the lowest priority.** It's fine for a drum to drop
  out for a moment while an effect borrows its voice; it isn't fine
  for the player to miss the warning sound.

## Things to try

- Make a laser: a quick slide down on a square wave with a thin pulse
  width.
- Make the jump sound go higher the longer a key is held.
- Use `voicep` to stop a coin sound being cut off by the next coin,
  by using voice 7 when voice 6 is busy.
- Mute the song's tune while a "game over" jingle plays on its
  voice, then unmute it.
- Write a plan of voices for a game you'd like to make.
