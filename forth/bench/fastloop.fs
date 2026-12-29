\ whileloop.fs with its two variables in the fast area (FAST)
fast variable i variable s banked
: w 0 i ! 0 s ! begin i @ 1000 < while 1 i +! i @ s +! repeat ;
: run 100 0 do w loop ;
run w s @ u. cr
