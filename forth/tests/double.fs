\ double.fs: the Double-Number word set
\ D+ D- with carries and borrows across the cells
1. 2. d+ d. 65535. 1. d+ d. -1. 1. d+ d. 0. 1. d- d. 65536. 1. d- d. cr
\ DNEGATE DABS D2* D2/ (D2/ keeps the sign)
5. dnegate d. -5. dnegate d. 0. dnegate d. -70000. dabs d. 70000. dabs d. cr
32768. d2* d. -1. d2* d. 65536. d2/ d. -1. d2/ d. -3. d2/ d. cr
\ D0< D0= D= D< DU< (D< signed, DU< unsigned; the low cells differ only)
-1. d0< . 0. d0< . 0. d0= . 65536. d0= . 5. 5. d= . 5. 6. d= . 65536. 0. d= . cr
1. 2. d< . 2. 1. d< . -1. 1. d< . 1. -1. d< . -1. 1. du< . 1. -1. du< . 65535. 65536. d< . cr
\ D>S DMAX DMIN 2ROT
-7. d>s . 1. 2. dmax d. -1. -2. dmax d. 1. 2. dmin d. -70000. 70000. dmin d. cr
1. 2. 3. 2rot d. d. d. cr
\ D.R (no space after)
123. 6 d.r -45. 6 d.r ." |" 1234567. 3 d.r ." |" cr
\ M*/: a 48-bit product, a symmetric quotient
100000. 3 7 m*/ d. -100000. 3 7 m*/ d. 100000. -3 7 m*/ d. cr
2147483647. 2 2 m*/ d. 1000000. 1000 1000 m*/ d. 7. 1 0 m*/
100000. 30000 1 m*/
\ the most negative double, which has no positive twin
-2147483648. 32767 32767 m*/ d. -2147483648. -1 1 m*/
\ 2CONSTANT 2VARIABLE 2LITERAL 2VALUE and TO
123456. 2constant big big d. : use-big big d. ; use-big cr
2variable dv dv 2@ d. 99999. dv 2! dv 2@ d. cr
: lit2 [ 70000. ] 2literal ; lit2 d. cr
1. 2value dval dval d. 500000. to dval dval d. : set-dval to dval ; -7. set-dval dval d. cr
: get-dval dval ; get-dval d. 5 value single 6 to single single . cr
