\ snowfall2.fs — the Forth half of version 2 (snowfall2.lg is the Logo
\ half): many flakes, each moving one pixel a frame (down, else down and
\ to the left, else down and to the right). FRAME moves every flake once
\ and says how many settled; Logo starts each of those again (SETTLED
\ gives which), deciding where and in what colour.

\ is the pixel at x y empty (and on the screen)?
: free? ( x y -- flag )
  over 0< 2 pick 319 > or if 2drop false else pixel 0= then ;

\ the flakes, 1 .. most: place and colour; and the ones that settled
200 constant most
create xs most 1+ cells allot  create ys most 1+ cells allot
create cs most 1+ cells allot  create done most cells allot
: >x ( i -- addr ) cells xs + ;  : >y ( i -- addr ) cells ys + ;
: >c ( i -- addr ) cells cs + ;
variable ndone

\ flake i starts at x y in colour c
: start ( i x y c -- )
  3 pick >c !  2 pick >y !  over >x !
  dup >x @  over >y @  rot >c @  setpixel ;

\ the flake moving: which, and where it is
variable fi  variable fx  variable fy

: open? ( dx -- flag )  fx @ +  fy @ 1+  free? ;
: settle ( -- )  fi @  ndone @ cells done + !  1 ndone +! ;
: moveto ( dx -- )  \ rub it out, step, draw it again
  fx @ fy @ 0 setpixel
  fx @ +  dup fi @ >x !
  fy @ 1+  dup fi @ >y !
  fi @ >c @ setpixel ;

\ flake i moves one pixel, or settles
: fly ( i -- )
  dup fi !  dup >x @ fx !  >y @ fy !
  fy @ 238 > if settle exit then
  0 open? if 0 moveto exit then
  -1 open? if -1 moveto exit then
  1 open? if 1 moveto exit then
  settle ;

\ every flake 1 .. n moves once; how many settled
: frame ( n -- k )
  0 ndone !  most min  1+ 1 ?do i fly loop  ndone @ ;

\ the jth (1 ..) of those
: settled ( j -- i )  1- cells done + @ ;
