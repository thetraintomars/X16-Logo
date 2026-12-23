# 52. Music that changes

Music in a film follows what's happening: quiet while things are calm,
louder and faster when there's danger. Games do the same, and they
can't know in advance when things will happen. This chapter makes
music that changes while it plays, without a gap or a jolt: moving
from one section to another, adding and removing layers, fading out,
and keeping pictures in time with the beat.

The examples use these patterns, a calm section and a busier one, on
the same voices as chapter 51's song:

```logo
to music.setup
setinstrument 17 0
setinstrument 20 33
setvolume 20 52
setwave 3 "noise
setenvelope 3 [0 4 0 2]
setvolume 3 40
setwave 4 "triangle
setenvelope 4 [0 8 0 4]
pattern "calm [[17 e4 - - - g4 - - - a4 - - - g4 - - -]
               [20 c2 - - - - - - - a1 - - - - - - -]
               [3  . . . . c7 . . . . . . . c7 . . .]
               [4  c2 . . . . . . . c2 . . . . . . .]]
pattern "busy [[17 e5 d5 c5 d5 e5 . e5 . d5 c5 d5 . c5 . . .]
               [20 c2 . c2 . c2 . c2 . a1 . a1 . a1 . a1 .]
               [3  c7 c7 c7 c7 c7 c7 c7 c7 c7 c7 c7 c7 c7 c7 c7 c7]
               [4  c2 . . . c2 . . . c2 . . . c2 . . .]]
settempo 110
end
```

```logo
music.setup
```

## Moving to another section

While a song is playing, a new `playsong` or `loopsong` doesn't cut
it off in the middle of a bar. It waits until the pattern that's
playing ends, then starts. So a game can start the calm music, and
whenever danger arrives, ask for the busy music:

```logo
loopsong [calm]
wait 60
loopsong [busy]
```

The calm pattern finishes its bar and the busy one takes over on the
beat, as a band would do it. `currentpattern` says which pattern is
playing, and `beatnumber` which beat of it, from 1:

```logo
show currentpattern
wait 140
show currentpattern
stopsong
```

```text
calm
busy
```

Both say nothing useful when no song is playing: `currentpattern`
outputs the empty list, and `beatnumber` 0.

## Leaving a loop early

A song can be a list of patterns, such as `[intro loop loop loop end]`.
Sometimes the music has to move on sooner, say when the player leaves
a room. `nextpattern` moves on to the next pattern in the song at the
next beat, without waiting for the bar to end:

```logo
playsong [calm calm calm busy]
wait 40
nextpattern
```

A beat is the smallest jump that still sounds musical. In a `loopsong`
the pattern after the last one is the first again.

## Layers

Another way to change the music is to add and take away instruments.
`mute` silences one voice's track, and `unmute` brings it back, while
the song plays on and stays in time:

```logo
loopsong [busy]
mute 17
mute 20
wait 120
unmute 20
wait 120
unmute 17
wait 120
stopsong
```

That starts with only the drums, adds the bass, then the tune. Games
use this a lot: one song, with more layers as the level gets harder,
or the drums alone while the player is hiding.

A voice stays muted until it's unmuted, even across songs, so a muted
voice is free for something else. Chapter 53 uses that for sound
effects.

## Faster and slower

`settempo` works while a song plays, so the music can speed up as a
timer runs out:

```logo
to hurry
loopsong [busy]
for [tempo 110 200 10] [settempo :tempo wait 40]
stopsong
settempo 110
end
```

```logo
hurry
```

## Fading out

`fade` takes a time in sixtieths of a second and makes the song
quieter and quieter over that time, until it's silent, then stops it:

```logo
loopsong [calm]
wait 60
fade 120
wait 130
print songp
```

```text
false
```

Only the song fades: a `note` played on another voice keeps its
volume. A `playsong` or `loopsong` given during a fade waits until the
fade has ended, then starts at full volume, so going from one tune to
the next is two lines:

```logo
loopsong [calm]
wait 60
fade 60
loopsong [busy]
wait 120
stopsong
```

`fade 0` stops the song at once, like `stopsong`.

## In time with the beat

`when [beat]` runs an instruction list at the start of every beat of
the song. It's how pictures keep time with the music: a flash of
colour, a dancing turtle, a light that pulses.

```logo
to dance
cs pd
loopsong [calm calm busy busy]
when [beat] [rt 90 fd ifelse equalp currentpattern "busy [40] [20]]
end
```

```logo norun
dance
```

The turtle draws a step of a square on every beat, bigger steps when
the music's busy. `clearwhens` and then `stopsong` end it.

`beatnumber` lets a WHEN pick out particular beats. This one changes
the pen colour on the first beat of every bar, which is how chapter
51's demo flashes:

```logo norun
when [beat] [if beatnumber = 1 [setpc 1 + random 15]]
```

Like every WHEN, the instructions run between Logo's own, so keep them
short: the music itself never waits for them, but a slow one makes
the picture fall behind.

## Things to try

- Make a `danger` procedure that switches to the busy music, and a
  `safe` one that switches back.
- Start a song with every voice muted, then unmute one each bar for a
  build-up.
- Make the music fade out when a key is pressed, using `when [key]`.
- Use `when [beat]` to make a turtle hop up and down in time.
- Play `[calm busy]` and print the beat number on every beat, to see
  how many beats a pattern has.
