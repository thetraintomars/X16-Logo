\ Logo's whileloop.lg with two variables, 101 times; s wraps at 65536
variable i variable s
: w 0 i ! 0 s ! begin i @ 1000 < while 1 i +! i @ s +! repeat ;
: run 100 0 do w loop ;
run w s @ u. cr
