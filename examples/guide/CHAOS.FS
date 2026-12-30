\ CHAOS.FS: the chaos game's dots, for chapter 55

\ Forth has no RANDOM, so here is one: each new number is worked
\ out from the last, kept in SEED. RANDOM ( n -- r ) gives 0 to n-1.
variable seed  1234 seed !
: random ( n -- r )  seed @ 31421 * 6927 + dup seed !  um* nip ;

\ the corners: a table of the three x's, and one of the three y's
create xs  160 , 10 , 309 ,
create ys  10 , 229 , 229 ,

variable x  variable y

\ DOTS ( n -- ) draws n dots of the chaos game
: dots ( n -- )
  160 x !  120 y !
  0 do
    3 random cells
    dup xs + @  x @ + 2/  x !
    ys + @  y @ + 2/  y !
    x @ y @ 7 setpixel
  loop ;

\ CORNER ( i x y -- ) moves corner i (0, 1 or 2) to x y
: corner ( i x y -- )  rot cells  tuck ys + !  xs + ! ;
