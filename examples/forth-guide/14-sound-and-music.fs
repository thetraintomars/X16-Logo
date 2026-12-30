\ The words from the Forth guide's chapter 14-sound-and-music
\ (docs/forth-guide/14-sound-and-music.md; made by tools/check_forth_guide.py)

: beeps ( -- )  262 15 tone 330 15 tone 392 15 tone 523 30 tone ;

: scale ( voice -- )  73 60 do dup i midi 10 note loop drop ;

: chord ( -- )  1 60 midi 60 note  2 64 midi 60 note  3 67 midi 60 note ;
