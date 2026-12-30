\ FALL.FS: one grain, from the top at x, in a colour, until it settles

\ is the pixel at x y empty (and on the screen)?
: free? ( x y -- flag )
  over 0< 2 pick 319 > or if 2drop false else pixel 0= then ;

variable gx  variable gy  variable gc

\ can it go to dx (-1, 0, 1) on the row below?
: open? ( dx -- flag )  gx @ +  gy @ 1+  free? ;

\ move it there: rub it out, step, draw it again
: step ( dx -- )
  gx @ gy @ 0 setpixel
  gx +!  1 gy +!
  gx @ gy @ gc @ setpixel ;

: fall ( x colour -- )
  gc !  gx !  0 gy !
  gx @ gy @ gc @ setpixel
  begin gy @ 239 < while
    0 open? if 0 step else
    -1 open? if -1 step else
    1 open? if 1 step else exit then then then
  repeat ;
