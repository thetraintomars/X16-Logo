\ fib 15, 51 times (Logo's fib.lg runs it once)
: fib dup 2 < if exit then dup 1- recurse swap 2 - recurse + ;
: run 50 0 do 15 fib drop loop ;
run 15 fib . cr
