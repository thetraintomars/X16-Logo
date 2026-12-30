\ The words from the Forth guide's chapter 10-how-forth-works
\ (docs/forth-guide/10-how-forth-works.md; made by tools/check_forth_guide.py)

: say-hi ( -- )  ." [compiling!] " ; immediate
: test ( -- )  say-hi 1 . ;

: unless ( flag -- )  postpone 0= postpone if ; immediate
: check ( n -- )  0> unless ." not positive" then cr ;

: hello ( -- )  ." hello" cr ;

: twice ( xt -- )  dup execute execute ;

defer greet
: polite ( -- )  ." Good morning." cr ;
: casual ( -- )  ." Hi!" cr ;
: arrive ( -- )  greet ;

: my-constant ( n "name" -- )  create ,  does> ( -- n ) @ ;

: counter ( "name" -- )  create 0 ,  does> ( -- n ) dup @ 1+ dup rot ! ;

: factorial ( n -- n! )  dup 1 > if dup 1- recurse * then ;
