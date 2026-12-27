\ the sum of 1 to 1000, 101 times (Logo's forloop.lg once)
: sum 0. 1001 1 do i m+ loop ;
: run 100 0 do sum 2drop loop ;
run sum d. cr
