\ The words from the Forth guide's chapter 13-the-turtle
\ (docs/forth-guide/13-the-turtle.md; made by tools/check_forth_guide.py)

: new-picture ( -- )  penup home pendown clean ;

: square ( size -- )  4 0 do dup forward 90 right loop drop ;

: polygon ( sides size -- )  swap dup 0 do over forward 360 over / right loop 2drop ;

: dashes ( n -- )  0 do 5 forward penup 5 forward pendown loop ;

: spiral ( -- )  100 2 do i forward 91 right 2 +loop ;

: tree ( size -- )
  dup 8 < if drop exit then
  dup forward
  30 left  dup 2 3 */ recurse
  60 right dup 2 3 */ recurse
  30 left  back ;
