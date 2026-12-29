\ an array summed and written through addresses worked out as it runs
\ (@ and ! on the stack's address, not a compiled one), 100 times
create a 200 cells allot
: fill-a 200 0 do i a i cells + ! loop ;
: sum-a 0 200 0 do a i cells + @ + loop ;
: run 100 0 do fill-a sum-a drop loop ;
run sum-a u. cr
