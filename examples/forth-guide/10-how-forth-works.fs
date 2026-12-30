\ The words from the Forth guide's chapter 10-how-forth-works
\ (docs/forth-guide/10-how-forth-works.md; made by tools/check_forth_guide.py)

: check ( n -- )  0> if ." positive" then cr ;

: say-hi ( -- )  ." [compiling!] " ; immediate
: test ( -- )  say-hi 1 . ;

: unless ( flag -- )  postpone 0= postpone if ; immediate
: warn ( n -- )  0> unless ." not positive" then cr ;

: hello ( -- )  ." hello" cr ;

variable job

: twice ( xt -- )  dup execute execute ;

: each-number ( xt -- )  6 1 do i over execute loop drop ;
: square. ( n -- )  dup * . ;

: hello-twice ( -- )  ['] hello twice ;

: say-yes ( -- )  ." yes" cr ;
: say-no ( -- )  ." no" cr ;
: say-maybe ( -- )  ." maybe" cr ;
create answers  ' say-yes ,  ' say-no ,  ' say-maybe ,
: answer ( n -- )  cells answers + @ execute ;

defer greet
: polite ( -- )  ." Good morning." cr ;
: casual ( -- )  ." Hi!" cr ;
: arrive ( -- )  greet ;

: my-constant ( n "name" -- )  create ,  does> ( -- n ) @ ;

: counter ( "name" -- )  create 0 ,  does> ( -- n ) dup @ 1+ dup rot ! ;

: factorial ( n -- n! )  dup 1 > if dup 1- recurse * then ;
