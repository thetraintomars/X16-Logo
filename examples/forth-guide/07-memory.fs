\ The words from the Forth guide's chapter 07-memory
\ (docs/forth-guide/07-memory.md; made by tools/check_forth_guide.py)

create scores 5 cells allot

: score ( i -- addr )  cells scores + ;

: .scores ( -- )  5 0 do i score ? loop cr ;

: total ( -- n )  0  5 0 do i score @ + loop ;
: best ( -- n )  0  5 0 do i score @ max loop ;

create days-in 31 , 28 , 31 , 30 , 31 , 30 , 31 , 31 , 30 , 31 , 30 , 31 ,
: days ( month -- n )  1- cells days-in + @ ;

create counts 10 allot
: tally ( digit -- )  counts + dup c@ 1+ swap c! ;

: stars ( n -- )  0 ?do ." *" loop ;
: chart ( -- )  10 0 do i . i counts + c@ stars cr loop ;

create a 4 cells allot  create b 4 cells allot
