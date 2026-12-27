\ recursion 50 deep, 200 times (Logo's deeprec.lg: 1000 deep, 10 times)
: depth dup 0= if exit then 1- recurse 1+ ;
: run 200 0 do 50 depth drop loop ;
run 50 depth . cr
