\ far.fs: far memory: FAR-BUFFER:, FAR@ FAR! FAR-C@ FAR-C!, FAR-MOVE FAR-FILL, FAR-UNUSED
\ (a far address is a double: bank * 8192 + offset; high cell 0: near)
100000. far-unused d< . cr
20000 far-buffer: big  100 far-buffer: small
\ the first buffer starts at bank 33 (forth.h FIXED_BANKS); small follows big
big d. small big d- d. cr
1234 big far! big far@ . 65 big 1 m+ far-c! big 1 m+ far-c@ . big far-c@ . cr
\ a cell across a bank's end, and a byte past the first bank
-2 big 8191 m+ far! big 8191 m+ far@ . big 8192 m+ far-c@ . cr
\ FAR-FILL and FAR-MOVE across banks; to and from data space (high cell 0)
big 16384 42 far-fill big 8190 m+ far-c@ . big 16383 m+ far-c@ . cr
create here-buf 40 allot  here-buf 40 7 fill
here-buf 0 big 8180 m+ 40 far-move big 8180 m+ far-c@ . big 8219 m+ far-c@ . big 8220 m+ far-c@ . cr
s" HELLO" drop 0 small 5 far-move small pad 0 5 far-move pad 5 type cr
\ overlapping, both ways
small 6 m+ 10 0 far-fill  1 small 6 m+ far-c! 2 small 7 m+ far-c! 3 small 8 m+ far-c!
small 6 m+ small 7 m+ 3 far-move small 7 m+ far-c@ . small 9 m+ far-c@ . cr
small 7 m+ small 6 m+ 3 far-move small 6 m+ far-c@ . small 8 m+ far-c@ . cr
\ backward across a bank's end: bytes 8190-8193 moved up 2
: b! big rot m+ far-c! ;  1 8190 b! 2 8191 b! 3 8192 b! 4 8193 b!
big 8190 m+ big 8192 m+ 4 far-move big 8192 m+ far-c@ . big 8195 m+ far-c@ . big 8191 m+ far-c@ . cr
\ an ordinary address across $9FFF into data space, read
40958 0 pad 0 4 far-move pad c@ 40958 c@ = pad 3 + c@ 40961 c@ = and . cr
\ the fast area and data space's banked half through FAR-MOVE
fast variable fv banked 4242 fv ! fv 0 small 2 far-move small far@ . cr
\ MARKER gives far memory back
far-unused marker gone 30000 far-buffer: huge gone far-unused d= . cr
\ too much: -8
\ too much: -8 (all of it taken, 60000 bytes at a time), then given back
far-unused marker all-far : grab begin 60000 (far-allot) 2drop again ;
' grab catch . far-unused 60000. d< . all-far far-unused d= . cr
\ no such far address (-9): a high cell past 31, bank 255 (past the
\ allocator's on 2 MB, past the machine on 512 KB), an ordinary run past $FFFF
0 32 ' far@ catch . 2drop  57344 31 ' far-c@ catch . 2drop
:noname 65530 0 pad 0 10 far-move ; catch . cr
