\ far memory: 10000 FAR@ and FAR! pairs, and an 8 KB FAR-MOVE 10 times
16384 far-buffer: fb
: w 10000 0 do fb i 2* 16383 and m+ 2dup 2>r far@ 1+ 2r> far! loop ;
: m 10 0 do fb fb 8192 m+ 8192 far-move loop ;
w m fb far@ u. cr
