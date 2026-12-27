\ peephole.fs: the code the compiler fuses must work like the plain words
\ a comparison followed by IF, both ways, with and without a literal
: t= = if 1 else 0 then ;
: t<> <> if 1 else 0 then ;
: t< < if 1 else 0 then ;
: t> > if 1 else 0 then ;
: tu< u< if 1 else 0 then ;
3 3 t= . 3 4 t= . 3 4 t<> . 4 4 t<> . 256 1 t= . 1 257 t<> . cr
-5 3 t< . 3 -5 t< . 3 3 t< . -32768 32767 t< . 32767 -32768 t< . cr
-5 3 t> . 3 -5 t> . 3 3 t> . -32768 32767 t> . 32767 -32768 t> . cr
1 -1 tu< . -1 1 tu< . 5 5 tu< . cr
: l= 300 = if 1 else 0 then ;
: l<> 300 <> if 1 else 0 then ;
: l< -2 < if 1 else 0 then ;
: l> -2 > if 1 else 0 then ;
: lu< 300 u< if 1 else 0 then ;
300 l= . 44 l= . 556 l= . 300 l<> . 44 l<> . cr
-3 l< . -2 l< . -1 l< . -3 l> . -2 l> . -1 l> . 32767 l> . -32768 l< . cr
299 lu< . 300 lu< . -1 lu< . cr
: z 0= if 1 else 0 then ;
: zl 0< if 1 else 0 then ;
: zn 0<> if 1 else 0 then ;
0 z . 256 z . -1 zl . 0 zl . 256 zn . 0 zn . cr
\ WHILE and UNTIL
: wh 0 begin dup 10 < while 1+ repeat ;
: un 0 begin 1+ dup 7 = until ;
: un2 0 begin 1+ dup 5 > until ;
: wh2 5 begin dup while 1- repeat ;
wh . un . un2 . wh2 . cr
\ a literal that isn't just before: no fusing
: nf 5 dup < if 1 else 0 then ;
nf . cr
\ a THEN between the literal and the comparison
: tb if 7 else 8 then 7 = if 1 else 0 then ;
0 tb . 1 tb . cr
\ variables: @ ! C@ C! on a variable's address, in the data bank
variable a variable b
1234 a ! a @ . -1 b ! b @ . 65 a c! a c@ . a @ . cr
: inc a @ 1+ a ! ;
0 a ! inc inc inc a @ . cr
\ a fixed address in ordinary RAM ($0400, free for programs)
$0400 constant g
: gput g ! ; : gget g @ ; : gcput g c! ; : gcget g c@ ;
-2 gput gget . 300 gcput gcget . gget . cr
\ tail calls
: one 1 ;
: two 2 one ;
two . . cr
: down dup 0= if exit then 1- recurse ;
1000 down . cr
: maybe if one exit then 9 ;
0 maybe . 1 maybe . cr
: th if one then ;
0 th depth . 1 th . depth . cr
\ +! on a variable and on a fixed address
5 a ! 3 a +! -10 a +! a @ . 255 gput 1 g +! gget . -256 g +! gget . cr
