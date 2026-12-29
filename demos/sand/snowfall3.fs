\ snowfall3.fs — many snowflakes falling at once, all in Forth: every
\ frame each flake moves one pixel (down, else down and to the left,
\ else down and to the right); one that can't move settles, its pixel
\ left as snow, and a new flake starts somewhere along the top, so there
\ are always the same number falling. In FORTH.PRG: LORES, then
\ 40 100 SNOWFALL (40 flakes, 100 frames). snowfall1.lg is the same in
\ Logo.

\ a random number 0 .. n-1 (as sand3.fs's)
variable seed  12345 seed !
: random ( n -- r )  seed @ 31421 * 6927 + dup seed !  um* nip ;

\ is the pixel at x y empty (and on the screen)?
: free? ( x y -- flag )
  over 0< 2 pick 319 > or if 2drop false else pixel 0= then ;

\ the flakes' places: up to 200
200 constant most
create xs most cells allot  create ys most cells allot
: >x ( i -- addr ) cells xs + ;  : >y ( i -- addr ) cells ys + ;

\ flake i starts again at x, at row y
: start ( i x y -- )  2dup 1 setpixel  rot >r  r@ >y !  r> >x ! ;

\ the flake moving: which, and where it is
variable fi  variable fx  variable fy

: open? ( dx -- flag )  fx @ +  fy @ 1+  free? ;
: settle ( -- )  fi @  320 random  0 start ;
: moveto ( dx -- )  \ rub it out, step, draw it again
  fx @ fy @ 0 setpixel
  fx @ +  dup fi @ >x !
  fy @ 1+  dup fi @ >y !
  1 setpixel ;

\ flake i moves one pixel, or settles and a new one starts
: fly ( i -- )
  dup fi !  dup >x @ fx !  >y @ fy !
  fy @ 238 > if settle exit then
  0 open? if 0 moveto exit then
  -1 open? if -1 moveto exit then
  1 open? if 1 moveto exit then
  settle ;

\ n flakes for frames frames (white, colour 1, on black)
: snowfall ( n frames -- )
  swap most min swap
  over 0 ?do  i  320 random  100 random  start  loop
  0 ?do  dup 0 ?do i fly loop  loop  drop ;
