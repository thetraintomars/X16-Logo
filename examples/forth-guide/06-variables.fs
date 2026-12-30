\ The words from the Forth guide's chapter 06-variables
\ (docs/forth-guide/06-variables.md; made by tools/check_forth_guide.py)

variable score

variable lives
: new-game ( -- )  0 score !  3 lives ! ;
: hit ( -- )  10 score +! ;
: oops ( -- )  -1 lives +! ;
: status ( -- )  ." Score " score ?  ." Lives " lives ? cr ;

variable rolls
: count-evens ( n -- )  0 rolls !  0 do i 2 mod 0= if 1 rolls +! then loop ;

60 constant seconds/minute
24 constant hours/day

3 constant max-lives
: new-game ( -- )  0 score !  max-lives lives ! ;

5 value speed
