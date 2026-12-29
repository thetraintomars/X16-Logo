\ songs.fs: the song words, over x16-kit/song (Logo's notation)
song? . cr
pattern verse
  1 track: c4 - e4 - g4 - e4 -
  17 track: c3 . . . g2 - - -
end-pattern
pattern drums
  kit track: kick - snare - kick kick+hat snare/40 -
  2 track: c2/30 . . . g1 - - -
end-pattern
pattern Chorus
  3 track: 523 - 659 . 784/20 - - .
  18 track: 262 - - - a3 - - -
end-pattern
\ a song: its first pattern, a note sounding, then the end (tempo 120:
\ a second a pattern, 125 ms a step). In a word, so the line's lookups
\ are done before it plays: at 200 ms voice 1 holds e4 and track 17's
\ c3 (step 0) has ended, however fast the interpreter is.
: first-steps playsong song? . currentpattern type space 200 ms 1 voice-level 0> . 17 voice? . cr ;
s" verse chorus" first-steps
2500 ms song? . currentpattern . drop beatnumber . cr
\ looped, faster, with drums: still playing; then stopped
drum kick . drum snare . drum drum40 . cr
drum kick 2 60 midi setdrum
240 settempo s" drums verse" loopsong 1500 ms song? . beatnumber 0> . cr
kit mute 17 mute nextpattern 300 ms kit unmute 17 unmute song? . stopsong song? . cr
\ a fade ends it
s" chorus" loopsong 30 fade 1000 ms song? . cr
\ a song after the one playing, and QUIET stops it all
s" verse" playsong s" drums" playsong song? . quiet song? . sound? . cr
\ replacing a pattern, erasing one
pattern verse
  4 track: c5 d5 e5 f5
end-pattern
s" verse" playsong currentpattern type space 600 ms song? . cr
erasepattern chorus ." erased" cr
\ mistakes
s" chorus" playsong
1 track: c4
pattern bad
  1 track: c4 x9 -
pattern bad
  1 track: c4 d4
  2 track: c4
end-pattern
pattern bad
  1 track: c4/99
  26 track: c4
  1 track: h4
end-pattern
drum nosuch
120 settempo 10 settempo
drum kick 30 60 midi setdrum
erasepatterns s" verse" playsong
