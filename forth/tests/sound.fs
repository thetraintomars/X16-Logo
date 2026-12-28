\ sound.fs: the sound words, over x16-kit/psg and x16-kit/fm. The
\ checksum is X16 Logo's for the same sounds on a PC (1561005543: the
\ Logo twin is in this test's notes, forth/tests/sound.lg)
: ud. <# #s #> type space ;
sound? . cr
\ TONE waits; BGTONE's queue plays on
440 2 tone sound? .
523 6 bgtone 0 3 bgtone 659 6 bgtone sound? . 500 ms sound? . cr
\ an envelope, a note, its release
1 10 10 32 20 setenvelope 1 60 midi 10 note 1 voice? . 600 ms 1 voice? . cr
\ waves, pulse width, a speaker
2 2 setwave 2 440 5 note
3 3 setwave 3 20 setpulse 3 1 setpan 3 64 midi 5 note
\ FM: a ROM instrument, volume, pan, a MIDI note and one in hertz
17 73 setinstrument 17 50 setvolume 17 2 setpan 17 69 midi 10 note 17 voice? .
18 440 10 note
\ the LFO
6 2 setwobble 17 3 setvibrato 18 2 settremolo
\ an instrument of one's own
create organ 199 c, 0 c, 1 c, 2 c, 4 c, 8 c, 32 c, 36 c, 40 c, 44 c,
  31 c, 31 c, 31 c, 31 c, 5 c, 5 c, 5 c, 5 c, 0 c, 0 c, 0 c, 0 c,
  31 c, 31 c, 31 c, 31 c,
19 organ setpatch 19 48 midi noteon 19 voice? . 19 noteoff 19 voice? . cr
600 ms sound? . cr
\ PLAY waits; BGPLAY's notes play on
s" t240 o4 l16 c d e" play ." played" cr
10 instrument s" o5 l16 c e g" bgplay sound? . 600 ms sound? . cr
\ QUIET stops everything
20 300 30 note sound? . quiet sound? . cr
sound-checksum ud. cr
1 voice-level . 17 voice-level . cr
\ mistakes
0 60 midi 10 note
25 60 midi 10 note
1 0 10 note
17 12 midi 10 note
1 4 setwave
17 1 setwave
1 73 setinstrument
53 0 setwobble
128 midi
