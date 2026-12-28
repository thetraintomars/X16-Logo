\ coreext2.fs: 2>R 2R> 2R@ WITHIN PICK ROLL PAD UNUSED PARSE PARSE-NAME
\ SOURCE-ID REFILL SAVE-INPUT RESTORE-INPUT S\" BUFFER: MARKER [COMPILE]
: 2r-test 1 2 2>r 2r@ 2r> ; 2r-test . . . . cr
\ WITHIN: lo <= n < hi, and wrapping ranges (unsigned)
5 1 10 within . 1 1 10 within . 10 1 10 within . 0 1 10 within . cr
-5 -10 0 within . 5 10 1 within . 0 10 1 within . cr
\ PICK ROLL
10 20 30 0 pick . 2 pick . . . . cr
10 20 30 2 roll . . . cr 10 20 30 0 roll . . . cr
1 5 pick
\ PAD UNUSED
\ PAD is fixed at the top of data space, just past what UNUSED counts
pad here unused + = . here 10 allot pad - here 10 - pad - = . s" padtext" pad swap move pad 7 type cr
\ PARSE PARSE-NAME
char ) parse abc def) type ." |" parse-name   xyz type ." |" cr
\ SOURCE-ID: 0 here, -1 in EVALUATE
source-id . s" source-id ." evaluate cr
\ REFILL: the next line of the input becomes the line being read
: next-line refill . source type ."  <- " ;
next-line
1 2 + .
cr s" refill ." evaluate cr
\ SAVE-INPUT RESTORE-INPUT: read part of a line twice
variable once
\ (the second time round starts just after SAVE-INPUT, so it isn't run again)
save-input 1 . once @ 0= [if] -1 once ! restore-input . [then] depth . drop cr
\ S\"
s\" a\tb\"c\\d" type cr
s\" \x41\x42\x43" type s\" \z" nip . s\" \m" nip . s\" \q" type cr
: esc s\" x\ny" ; esc nip . cr
\ BUFFER:
10 buffer: buf buf 10 erase 42 buf ! buf @ . here buf - . cr
\ MARKER: the words, code and data space after it go
here marker forget-me : temp 5 ; temp . 100 allot forget-me here = . cr
temp
\ [COMPILE]: an immediate word compiled, and an ordinary one
: my-if [compile] if ; immediate : test-if 1 my-if ." yes" then ; test-if cr
: sq dup * ; : sq2 [compile] sq ; 3 sq2 . cr
