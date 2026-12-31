\ The words from the Forth guide's chapter 18-fixed-point
\ (docs/forth-guide/18-fixed-point.md; made by tools/check_forth_guide.py)

: .dec ( n places -- )
  >r dup abs 0 <# r> 0 ?do # loop [char] . hold #s rot sign #> type space ;

: */r ( a b c -- a*b/c, rounded )  >r m* r@ 2/ m+ r> sm/rem nip ;

: c>f ( c -- f )  9 5 */ 320 + ;

: temps ( -- )
  401 -100 do  i 1 .dec ." C is " i c>f 1 .dec ." F" cr  100 +loop ;

variable places   \ digits after the point so far; -1 before it
: fix ( addr len -- hundredths )
  dup 0= if nip exit then           \ nothing typed: 0
  -1 places !
  over c@ [char] - = dup >r if 1 /string then
  0 rot rot  over + swap ?do
    i c@ [char] . = if 0 places ! else
      places @ 2 < if
        10 *  i c@ [char] 0 - +
        places @ 0< 0= if 1 places +! then
      then
    then
  loop
  2 places @ 0 max ?do 10 * loop
  r> if negate then ;

create typed 20 allot
: ask ( -- hundredths )  ." Price? " typed 20 accept typed swap fix ;

4096 constant one
: fx* ( a b -- a*b )  m* swap 12 rshift swap 4 lshift or ;
: fx/ ( a b -- a/b )  one swap */ ;
: fx. ( n -- )  10000 one */ 4 .dec ;

64 constant px
variable bx  variable by  variable vx  variable vy
: ball ( vx vy -- )
  vy ! vx !  0 bx !  239 px * by !
  begin
    bx @ px /  by @ px /  7 setpixel
    vx @ bx +!  vy @ by +!  4 vy +!
  by @ 239 px * >  bx @ 319 px * >  or until ;

create sines
0 , 71 , 143 , 214 , 286 , 357 , 428 , 499 , 570 , 641 ,
711 , 782 , 852 , 921 , 991 , 1060 , 1129 , 1198 , 1266 , 1334 ,
1401 , 1468 , 1534 , 1600 , 1666 , 1731 , 1796 , 1860 , 1923 , 1986 ,
2048 , 2110 , 2171 , 2231 , 2290 , 2349 , 2408 , 2465 , 2522 , 2578 ,
2633 , 2687 , 2741 , 2793 , 2845 , 2896 , 2946 , 2996 , 3044 , 3091 ,
3138 , 3183 , 3228 , 3271 , 3314 , 3355 , 3396 , 3435 , 3474 , 3511 ,
3547 , 3582 , 3617 , 3650 , 3681 , 3712 , 3742 , 3770 , 3798 , 3824 ,
3849 , 3873 , 3896 , 3917 , 3937 , 3956 , 3974 , 3991 , 4006 , 4021 ,
4034 , 4046 , 4056 , 4065 , 4074 , 4080 , 4086 , 4090 , 4094 , 4095 ,
4096 ,

: quarter ( 0-90 -- n )  cells sines + @ ;
: sin ( degrees -- n )
  360 mod dup 0< if 360 + then      \ now 0 to 359
  dup 180 < if
    dup 90 > if 180 swap - then quarter
  else
    180 -  dup 90 > if 180 swap - then quarter negate
  then ;
: cos ( degrees -- n )  90 + sin ;

: spot ( r degrees -- x y )
  2dup cos fx* 160 +  rot rot sin fx*  120 swap - ;

: blob ( x y colour -- )
  >r  over 2 - over 2 -  2swap 2 + swap 2 + swap  r> fillrect ;
: hand ( r degrees colour -- )  >r 160 120 2swap spot r> line ;
: face ( -- )  360 0 do 100 i spot 1 blob 30 +loop ;

create corners
-1 , -1 , -1 ,   1 , -1 , -1 ,   1 , 1 , -1 ,   -1 , 1 , -1 ,
-1 , -1 ,  1 ,   1 , -1 ,  1 ,   1 , 1 ,  1 ,   -1 , 1 ,  1 ,
create edges
0 , 1 ,  1 , 2 ,  2 , 3 ,  3 , 0 ,  4 , 5 ,  5 , 6 ,  6 , 7 ,  7 , 4 ,
0 , 4 ,  1 , 5 ,  2 , 6 ,  3 , 7 ,
60 value size
: corner ( n -- x y z )
  3 * cells corners +
  dup @ size *  over cell+ @ size *  rot 2 cells + @ size * ;

variable ca  variable sa  variable cb  variable sb
: angles ( ay ax -- )  dup cos cb ! sin sb !  dup cos ca ! sin sa ! ;
: turn-y ( x y z -- x y z )
  >r swap  dup ca @ fx*  r@ sa @ fx* +
  r> ca @ fx*  rot sa @ fx* -  >r swap r> ;
: turn-x ( x y z -- x y z )
  >r  dup cb @ fx*  r@ sb @ fx* -
  swap sb @ fx*  r> cb @ fx* + ;

create flat 16 cells allot
: flatten ( x y z -- x y )
  400 + >r  400 r@ */ 120 swap -  swap 400 r> */ 160 +  swap ;
: view ( ay ax -- )
  angles  8 0 do  i corner turn-y turn-x flatten  i 2* cells flat + 2!  loop ;
: point ( n -- x y )  2* cells flat + 2@ ;
: wire ( colour -- )
  12 0 do  i 2* cells edges + 2@ >r point r> point 4 pick line  loop drop ;

: spin ( -- )
  true setxor  360 0 do  i 20 view 7 wire 7 wire  5 +loop  false setxor ;

create rules
0 , 0 , 0 , 655 , 0 , 0 ,                \ the stem
3482 , 164 , -164 , 3482 , 0 , 3277 ,    \ the fern, smaller, higher
819 , -1065 , 942 , 901 , 0 , 3277 ,     \ the leaf on the left
-614 , 1147 , 1065 , 983 , 0 , 901 ,     \ the leaf on the right
variable rule  variable x  variable y
: k ( n -- v )  cells rule @ + @ ;
: step ( -- )
  x @ 0 k fx*  y @ 1 k fx* +  4 k +
  x @ 2 k fx*  y @ 3 k fx* +  5 k +  y ! x ! ;

variable seed  1 seed !
: random ( -- u )
  seed @  dup 7 lshift xor  dup 9 rshift xor  dup 8 lshift xor  dup seed ! ;
: choose ( n -- 0..n-1 )  random um* nip ;
: pick-rule ( -- )
  100 choose  dup 1 < if drop 0 else  dup 86 < if drop 1 else
  93 < if 2 else 3 then then then
  6 * cells rules + rule ! ;

variable cx  variable cy  variable zoom
: plot ( colour -- )
  x @ cx @ - zoom @ one */ 160 +
  cy @ y @ - zoom @ one */ 120 +
  over 320 u< over 240 u< and if rot setpixel else drop 2drop then ;
: fern ( n colour -- )
  1 seed !  0 x !  0 y !  swap 0 do pick-rule step dup plot loop drop ;
: whole ( -- )  512 cx !  10240 cy !  48 zoom ! ;
