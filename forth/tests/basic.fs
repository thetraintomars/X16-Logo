\ basic.fs: arithmetic, stack words, definitions and control structures
2 3 + . cr
10 3 - . 7 -2 * . 100 7 / . 100 7 mod . -7 2 / . cr
1 2 3 rot . . . cr
5 dup * . 9 2 swap - . cr
: sq dup * ;
: cube dup sq * ;
3 sq . 4 cube . cr
: sign dup 0< if drop -1 else 0= if 0 else 1 then then ;
-5 sign . 0 sign . 7 sign . cr
: count 5 0 do i . loop ;
count cr
: tri 0 swap 1+ 1 do i + loop ;
100 tri . cr
: down 0 10 do i . -2 +loop ;
down cr
: findit 10 0 do i 4 = if i . leave then loop ." done" ;
findit cr
: skip 0 0 ?do ." never" loop ." skipped" ;
skip cr
variable v 42 v ! v @ . 8 v +! v @ . cr
100 constant hundred hundred 1+ . cr
: fib dup 2 < if exit then dup 1- recurse swap 2 - recurse + ;
15 fib . cr
: grow 1 begin dup 1000 < while 2* repeat ;
grow . cr
: tens 0 begin 10 + dup 50 = until ;
tens . cr
hex ff . 10 . decimal 255 . $ff . %101 . cr
1000000. d. 30000 30000 um* d. -1. 5 m+ d. cr
.( interpreting) cr
depth . 1 2 3 depth . 2drop drop cr
' sq 7 swap execute . cr
: nest 3 0 do 2 0 do j 10 * i + . loop loop ;
nest cr
char A emit char B emit cr
nosuchword
1 0 /
drop
: broken if ;
5 5 = . 5 6 = . 3 4 < . 4 3 > . -1 1 u< . cr
