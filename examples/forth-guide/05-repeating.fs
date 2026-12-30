\ The words from the Forth guide's chapter 05-repeating
\ (docs/forth-guide/05-repeating.md; made by tools/check_forth_guide.py)

: count-up ( -- )  6 1 do i . loop cr ;

: stars ( n -- )  0 do ." *" loop cr ;

: row ( n -- )  11 1 do dup i * . loop drop cr ;

: table ( -- )  6 1 do i row loop ;

: fives ( -- )  30 0 do i . 5 +loop cr ;
: countdown ( -- )  0 10 do i . -1 +loop ." Lift off!" cr ;

: sum-to ( n -- sum )  0 swap 1+ 1 do i + loop ;

: factorial ( n -- n! )  1 swap 1+ 1 do i * loop ;

: stars? ( n -- )  0 ?do ." *" loop cr ;

: halves ( n -- )  begin dup . 2 / dup 1 < until drop cr ;

: digits ( n -- count )  0 swap begin dup 0> while 10 / swap 1+ swap repeat drop ;

: first-square-over ( n -- )  100 1 do i dup * over > if i . leave then loop drop cr ;
