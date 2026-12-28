\ postpone.fs: POSTPONE, COMPILE, and [IF] [ELSE] [THEN]
\ POSTPONE of an ordinary word: compiled when the new word runs
: plus1 postpone 1+ ; immediate
: inc plus1 ; 5 inc . cr
\ of an immediate word: its action, at that time
: my-if postpone if ; immediate
: my-then postpone then ; immediate
: pos? 0 > my-if ." pos" my-then ; 3 pos? -3 pos? cr
\ new control structures from old ones
: unless postpone 0= postpone if ; immediate
: neg? 0< unless ." not negative" then ; 4 neg? -4 neg? cr
\ >R and R> must be copied in, not called
: to-r postpone >r ; immediate
: from-r postpone r> ; immediate
: keep to-r 10 from-r + ; 1 keep . cr
\ a word made with CREATE, and a word written in C
create box 3 ,
: box-at postpone box ; immediate
: getbox box-at @ ; getbox . cr
: dot postpone . ; immediate
: show dot ; 77 show cr
\ COMPILE, with an xt
: sq dup * ;
: sq-in ['] sq compile, ; immediate
: fourth sq-in sq-in ; 3 fourth . cr
\ POSTPONE errors
: x postpone nosuchword ;
postpone dup
\ [IF] [ELSE] [THEN], at the prompt and in a definition
1 [if] ." yes" [else] ." no" [then] cr
0 [if] ." yes" [else] ." no" [then] cr
0 [if] nosuchword [then] ." skipped" cr
\ nested, and across lines
1 [IF] ." a"
  0 [if] ." b" [if] ." c" [else] ." d" [then] ." e"
  [else] ." f"
  [then]
[ELSE] ." g"
[THEN] cr
0 [if]
  1 [if] ." h" [else] ." i" [then]
[else] ." j" [then] cr
: choose [ 1 ] [if] 10 [else] 20 [then] ; choose . cr
\ in EVALUATE, and a skip that continues after it
s" 0 [if]" evaluate ." k" [then] ." l" cr
\ the peephole across a POSTPONE'd THEN: one immediate word compiles a
\ variable and THEN; the @ after it must not be fused with the variable
\ (the path that skips the variable would read the wrong address)
variable vv 42 vv !
: vv-then postpone vv postpone then ; immediate
: t3 if vv-then @ ; vv 0 t3 . 1 t3 . cr
