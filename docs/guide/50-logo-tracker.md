# 50. A tracker in Logo

A **tracker** is a music program that plays several voices from a
grid: one column for each voice, called a **track**, and one row for
each step of time. Trackers were how most music on home computers was
written, and they're still used today. This chapter builds a small one
in Logo, from lists and WHEN, to show how they work. Chapter 51 then
hands the same job to a player built into the X16.

## Writing music down as lists

A track is a list: the voice first, then one item for each step.

```logo
make "melody [2 c5 - e5 - g5 - e5 - c5 - - - . . . .]
make "bass   [1 c3 - - - - - - - g2 - - - - - - -]
```

Each step is one of three things:

| Step | Means |
|---|---|
| a pitch, such as `c5` | start a new note |
| `-` | keep holding the note that's playing |
| `.` | let the note go, and stay silent |

So `c5 - e5 -` is a C lasting two steps, then an E lasting two. A
**pattern** is a list of tracks that are played together, all the
same length:

```logo
make "verse (list :melody :bass)
```

## Playing one step

To play a step, look at each track's item for that step, and do what
it says. `item 1 + :step` skips the voice at the front:

```logo
to play.step :pattern :step
foreach :pattern [play.track ? :step]
end

to play.track :track :step
localmake "voice first :track
localmake "what item 1 + :step :track
if equalp :what "- [stop]
if equalp :what ". [noteoff :voice stop]
noteon :voice :what
end
```

NOTEON holds a note until the next NOTEOFF, or until another note on
the same voice cuts it off, which is exactly what a tracker needs: `-`
does nothing at all, and the note goes on.

## Playing a pattern

Now play every step in turn, waiting a step's length between them:

```logo
to play.pattern :pattern :steplength
localmake "steps (count first :pattern) - 1
for [step 1 :steps] [
  play.step :pattern :step
  wait :steplength
]
foreach :pattern [noteoff first ?]
end
```

A track's count includes the voice, so there's one step fewer than
that. The sum goes in a variable first, because FOR reads each item of
its list as one value: `:steps` works there, but a sum with brackets
round part of it doesn't.

```logo
setwave 1 "triangle
setvolume 2 40
play.pattern :verse 8
```

The `noteoff` at the end lets every voice go, so nothing is left
holding after the pattern ends.

## Playing in the background with WHEN

`play.pattern` keeps Logo busy until the music ends. A real tracker
plays while other things happen. `when [every n]` from chapter 11
runs an instruction list every n sixtieths of a second, so it can play
a step at a time in the background:

```logo
to start.tracker :pattern :steplength
make "song :pattern
make "step 1
make "steps (count first :pattern) - 1
when (list "every :steplength) [tracker.tick]
end

to tracker.tick
play.step :song :step
make "step 1 + remainder :step :steps
end
```

`remainder` makes the step go round from the last back to 1, so the
pattern plays over and over: a **loop**.

```logo norun
start.tracker :verse 8
```

The prompt comes back at once and the music goes on. Type `clearwhens`
to stop the tracker, then `quiet` to silence any note still held.

## A song from patterns

A **song** is a list of patterns played one after another. Patterns
can be played more than once, so a song only has to say which
pattern comes next:

```logo
make "chorus (list
  [2 a4 - - - g4 - - - f4 - e4 - d4 - - -]
  [1 f2 - - - - - - - g2 - - - - - - -])
make "tune (list :verse :verse :chorus :verse)
```

```logo
to play.song :song :steplength
foreach :song [play.pattern ? :steplength]
end
```

```logo
play.song :tune 8
```

## The tempo

The step length sets the tempo. A step is a quarter of a beat, so a
beat is 4 steps, and

    tempo = 60 × 60 ÷ (4 × step length) = 900 ÷ step length

| Step length | Tempo |
|---|---|
| 6 | 150 |
| 8 | 112 |
| 10 | 90 |
| 15 | 60 |

Only whole numbers of sixtieths are possible, so the tempos jump: 112,
then 128 with a step of 7, and nothing in between.

## When Logo is busy

The WHEN tracker plays in the background, but it's still Logo running
`tracker.tick`, between the instructions of whatever else is going on.
A long-running instruction holds it up. Try drawing while it plays:

```logo norun
start.tracker :verse 8
cs repeat 360 [fd 1 rt 1]
repeat 50 [print reverse [a b c d e f g h]]
```

Listen carefully, and the music stumbles a little whenever the turtle
draws or the screen scrolls. A big job, such as filling the screen or
loading a file, can stop it for a moment altogether. For games, where
a lot happens every frame, that's a problem.

The fix is to play the music in the same place the X16 keeps time:
the **interrupt** that happens 60 times a second whatever Logo is
doing. That's what the built-in tracker in the next chapter does, and
it reads patterns written in exactly this way.

## Things to try

- Add a third track, a PSG drum on the noise wave, using `c7` for a
  hi-hat on every other step.
- Give `play.track` a fourth kind of step, such as `^`, that plays the
  note before again, an octave up.
- Make `tracker.tick` change the pen colour at the start of every
  pattern, so the screen flashes in time.
- Write a procedure that turns chapter 49's `"x.x.` words into tracks.
- Make a song that gets faster each time round.
