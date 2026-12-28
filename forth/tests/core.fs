\ core.fs: the rest of Forth 2012's Core word set
\ SM/REM and FM/MOD at every sign: 7 2, -7 2, 7 -2, -7 -2
7 s>d 2 sm/rem . . -7 s>d 2 sm/rem . . 7 s>d -2 sm/rem . . -7 s>d -2 sm/rem . . cr
7 s>d 2 fm/mod . . -7 s>d 2 fm/mod . . 7 s>d -2 fm/mod . . -7 s>d -2 fm/mod . . cr
\ exact: no remainder, so floored and symmetric agree
-6 s>d 2 fm/mod . . 6 s>d -3 sm/rem . . cr
\ a full double dividend
100000. 7 sm/rem . . -100000. 7 fm/mod . . cr
\ /MOD / MOD still symmetric
-7 2 /mod . . -7 2 / . -7 2 mod . cr
\ M* */MOD */: the product is a double, so it doesn't overflow
300 300 m* d. -300 300 m* d. -300 -300 m* d. cr
1000 1000 3000 */ . 30000 3 4 */mod . . -1000 1000 3000 */ . cr
\ S>D MAX MIN
-5 s>d d. 5 s>d d. cr
3 9 max . -3 -9 max . 3 9 min . -3 -9 min . -32768 32767 max . cr
\ LSHIFT RSHIFT (RSHIFT is logical: no sign)
1 4 lshift . 1 15 lshift u. 256 4 rshift . -1 15 rshift . 5 0 lshift . cr
\ 2SWAP 2OVER 2@ 2!
1 2 3 4 2swap . . . . cr
1 2 3 4 2over . . . . . . cr
create pair 4 cells allot 10 20 pair 2! pair 2@ . . pair @ . cr
\ CELL+ CHAR+ CHARS ALIGN ALIGNED BL TRUE FALSE
100 cell+ . 100 char+ . 7 chars . align 101 aligned . bl . true . false . cr
\ FILL ERASE MOVE, overlapping both ways
create buf 10 allot
buf 10 char a fill buf 10 type cr
buf 2 + 3 erase buf c@ . buf 2 + c@ . buf 5 + c@ . cr
: setbuf s" 0123456789" buf swap move ;
setbuf buf buf 2 + 5 move buf 10 type space
setbuf buf 2 + buf 5 move buf 10 type cr
\ STATE >IN SOURCE
state @ . : st state @ ; immediate : use-st st literal ; use-st . cr
source swap drop . 99 >in @ . drop cr
: skip-rest source swap drop >in ! ; skip-rest 1 2 3 .
4 . cr
\ WORD FIND >NUMBER
bl word hello count type space char ) word abc) count type cr
bl word dup find . ' dup = . bl word if find . drop bl word nosuch find . count type cr
0. s" 123xyz" >number 2dup type space . drop d. cr
hex 0. s" ff" >number 2drop d. decimal cr
\ ENVIRONMENT? QUIT (QUIT keeps the stack, ends the line)
s" /COUNTED-STRING" environment? . cr
7 8 quit 9 .
.s cr drop drop
\ found by the Forth 2012 test suite (forth/suite.sh):
\ a negative ALLOT gives space back; past the start of data space is an error
here 16 allot -16 allot here = . -30000 allot
\ WHILE puts its branch under the BEGIN, so two WHILEs work, and REPEAT
\ can close an IF from outside the loop
: two-whiles begin dup 2 > while dup 5 < while dup 1+ repeat 123 else 345 then ;
1 two-whiles . . 3 two-whiles . . . . cr
: outer-if dup 0 > if 9 swap begin 1+ dup 3 > if exit then repeat ;
-6 outer-if . 1 outer-if . . cr
\ SOURCE in EVALUATE is the string itself
: src s" source" 2dup evaluate >r swap >r = r> r> = ; src . . cr
