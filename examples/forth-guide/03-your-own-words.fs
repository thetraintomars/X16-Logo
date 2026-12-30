\ The words from the Forth guide's chapter 03-your-own-words
\ (docs/forth-guide/03-your-own-words.md; made by tools/check_forth_guide.py)

: square ( n -- n*n )  dup * ;

: cube ( n -- n*n*n )  dup square * ;
: sum-of-squares ( a b -- a*a+b*b )  square swap square + ;

: greet ( -- )  ." Hello! " ;
: greet-three ( -- )  greet greet greet cr ;

\ conversions: everything in whole numbers
: feet>inches ( feet -- inches )  12 * ;
: inches>cm ( inches -- cm )  254 * 100 / ;   \ 2.54 cm an inch

: cube ( n -- n*n*n )
  dup      \ n n
  square   \ n n*n
  * ;      \ n*n*n

: greet ( -- )  ." Hi there! " ;

: twice ( n -- 2n )  2 * ;

include convert.fs
