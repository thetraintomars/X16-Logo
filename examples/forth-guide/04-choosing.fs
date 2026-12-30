\ The words from the Forth guide's chapter 04-choosing
\ (docs/forth-guide/04-choosing.md; made by tools/check_forth_guide.py)

: check-age ( age -- )  18 < if ." Too young" cr then ;

: even? ( n -- flag )  2 mod 0= ;
: describe ( n -- )  dup .  even? if ." is even" else ." is odd" then cr ;

: grade ( mark -- )
  dup 80 > if drop ." A" else
  dup 60 > if drop ." B" else
  40 > if ." C" else
  ." D" then then then cr ;

: day-name ( n -- )
  case
    1 of ." Monday" endof
    2 of ." Tuesday" endof
    3 of ." Wednesday" endof
    ." Some other day"
  endcase cr ;

: teen? ( age -- flag )  dup 12 > swap 20 < and ;

: clamp ( n -- n' )  0 max 100 min ;   \ 0 to 100
