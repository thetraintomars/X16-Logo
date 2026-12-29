\ far memory: 10000 F@ and F! pairs, and an 8 KB FMOVE 10 times
16384 far-buffer: fb
: w 10000 0 do fb i 2* 16383 and m+ 2dup 2>r f@ 1+ 2r> f! loop ;
: m 10 0 do fb fb 8192 m+ 8192 fmove loop ;
w m fb f@ u. cr
