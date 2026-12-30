\ The words from the Forth guide's chapter 09-when-things-go-wrong
\ (docs/forth-guide/09-when-things-go-wrong.md; made by tools/check_forth_guide.py)

: area ( w h -- area )  dup * ;

: area ( w h -- area )  * ;

: test-area ( -- )  3 4 area  depth 1 =  swap 12 =  and
  if ." area ok" else ." area WRONG" then cr ;

: sum-squares ( n -- sum )  0 swap 1+ 1 do i dup * .s cr + loop ;

: safe/ ( a b -- a/b )  dup 0= abort" Can't divide by zero" / ;

: risky ( n -- )  dup 10 > if 99 throw then . ;
: try ( n -- )  ['] risky catch ?dup if ." caught error " . drop then cr ;

: divide ( a b -- )  ['] / catch if ." can't" drop drop else . then cr ;
