\ sand3.fs — grains of sand falling one at a time, each one drawn as it
\ falls, pixel by pixel. Version 3 of 3: all in Forth (sand1.lg is all
\ Logo). In FORTH.PRG: LORES, then 20 SAND
\
\ A grain moves down if the pixel below it is empty, else down and to
\ the left, else down and to the right; when it can't move it stays.

\ a random number 0 .. n-1 (FORTH.PRG has no RANDOM: a simple
\ generator, the next seed's top bits scaled to n)
variable seed  12345 seed !
: random ( n -- r )  seed @ 31421 * 6927 + dup seed !  um* nip ;

\ is the pixel at x y empty (and on the screen)?
: free? ( x y -- flag )
  over 0< 2 pick 319 > or if 2drop false else pixel 0= then ;

\ the grain falling: where it is, and its colour
variable gx  variable gy  variable gc

\ can it go to dx (-1, 0, 1) on the row below?
: open? ( dx -- flag )  gx @ +  gy @ 1+  free? ;

\ move it there: rub it out, step, draw it again
: step ( dx -- )
  gx @ gy @ 0 setpixel
  gx +!  1 gy +!
  gx @ gy @ gc @ setpixel ;

\ one grain of the given colour, from the top at x, until it settles
: drop-grain ( x colour -- )
  gc !  gx !  0 gy !
  gx @ gy @ gc @ setpixel
  begin gy @ 239 < while
    0 open? if 0 step else
    -1 open? if -1 step else
    1 open? if 1 step else exit then then then
  repeat ;

\ sand: brown grains (colour 8) from near the middle of the top
: sand ( grains -- )  0 ?do  5 random 158 +  8 drop-grain  loop ;

\ snow: white flakes (colour 1) from anywhere along the top
: snow ( flakes -- )  0 ?do  320 random  1 drop-grain  loop ;
