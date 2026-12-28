\ numbers.fs: pictured numbers, . U. D. .R U.R .S
\ the pieces: <# # #S #> HOLD HOLDS SIGN
: show <# #s #> type ;
12345. show space 0. show cr
: money <# # # [char] . hold #s [char] $ hold #> type ;
1234. money space 5. money cr
: signed dup abs 0 <# #s rot sign #> type ;
-42 signed space 42 signed cr
: time 0 <# # 6 base ! # decimal [char] : hold #s #> type ;
125 time space 59 time cr
: tagged <# #s s" n=" holds #> type ;
7. tagged cr
\ in other bases, and the widest numbers
hex ff . -1 u. decimal 2 base ! 10 . decimal cr
-32768 . 65535 u. -1. d. 2147483647. d. cr
\ .R and U.R: right-aligned, no space after; wider than asked is kept
5 4 .r 42 4 .r -7 4 .r 12345 2 .r ." |" cr
7 3 u.r 65535 6 u.r ." |" cr
\ .S: the depth, then the cells, deepest first
.s cr
1 -2 3 .s cr
drop drop drop
\ too long for the buffer (a 32-digit binary double, plus a hold each)
: long 2 base ! <# #s 20 0 do [char] x hold loop #> decimal ;
-1. long
decimal 1 . cr
