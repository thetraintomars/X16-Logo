\ far.fs: far memory: FAR-BUFFER:, F@ F! FC@ FC!, FMOVE FFILL, FAR-UNUSED
\ (a far address is a double: bank * 8192 + offset; high cell 0: near)
100000. far-unused d< . cr
20000 far-buffer: big  100 far-buffer: small
\ the first buffer starts at bank 32 (forth.h FIXED_BANKS); small follows big
big d. small big d- d. cr
1234 big f! big f@ . 65 big 1 m+ fc! big 1 m+ fc@ . big fc@ . cr
\ a cell across a bank's end, and a byte past the first bank
-2 big 8191 m+ f! big 8191 m+ f@ . big 8192 m+ fc@ . cr
\ FFILL and FMOVE across banks; to and from data space (high cell 0)
big 16384 42 ffill big 8190 m+ fc@ . big 16383 m+ fc@ . cr
create here-buf 40 allot  here-buf 40 7 fill
here-buf 0 big 8180 m+ 40 fmove big 8180 m+ fc@ . big 8219 m+ fc@ . big 8220 m+ fc@ . cr
s" HELLO" drop 0 small 5 fmove small pad 0 5 fmove pad 5 type cr
\ overlapping, both ways
small 6 m+ 10 0 ffill  1 small 6 m+ fc! 2 small 7 m+ fc! 3 small 8 m+ fc!
small 6 m+ small 7 m+ 3 fmove small 7 m+ fc@ . small 9 m+ fc@ . cr
small 7 m+ small 6 m+ 3 fmove small 6 m+ fc@ . small 8 m+ fc@ . cr
\ backward across a bank's end: bytes 8190-8193 moved up 2
: b! big rot m+ fc! ;  1 8190 b! 2 8191 b! 3 8192 b! 4 8193 b!
big 8190 m+ big 8192 m+ 4 fmove big 8192 m+ fc@ . big 8195 m+ fc@ . big 8191 m+ fc@ . cr
\ an ordinary address across $9FFF into data space, read
40958 0 pad 0 4 fmove pad c@ 40958 c@ = pad 3 + c@ 40961 c@ = and . cr
\ the fast area and data space's banked half through FMOVE
fast variable fv banked 4242 fv ! fv 0 small 2 fmove small f@ . cr
\ MARKER gives far memory back
far-unused marker gone 30000 far-buffer: huge gone far-unused d= . cr
\ too much: -8
\ too much: -8 (all of it taken, 60000 bytes at a time), then given back
far-unused marker all-far : grab begin 60000 (far-allot) 2drop again ;
' grab catch . far-unused 60000. d< . all-far far-unused d= . cr
\ no such far address (-9): a high cell past 31, bank 255 (past the
\ allocator's on 2 MB, past the machine on 512 KB), an ordinary run past $FFFF
0 32 ' f@ catch . 2drop  57344 31 ' fc@ catch . 2drop
:noname 65530 0 pad 0 10 fmove ; catch . cr
