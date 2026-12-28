\ catch.fs: CATCH and THROW
\ no error: 0, and what the word left
: ok-word 1 2 ; ' ok-word catch . . . cr
\ a THROW: its number, and the stack as CATCH found it (without the xt)
: thrower 10 20 99 throw ; 5 ' thrower catch . . cr
: zero 7 0 throw ; ' zero catch . . cr
\ errors from the system give Forth 2012's codes
: under drop drop drop ; ' under catch . cr
: div 1 0 / ; ' div catch . cr
: undef s" nosuchword" evaluate ; ' undef catch . cr
: aborts abort ; ' aborts catch . cr
' dup ' >body catch . drop cr
\ nested CATCH: the inner one catches, the outer sees 0
: inner ['] thrower catch ; ' inner catch . . cr
\ THROW out of loops: the loop stack is put back
: looper 10 0 do i 5 = if i throw then loop ;
: count3 3 0 do i . loop ;
' looper catch . count3 cr
\ out of deep calls: the return stack is put back, and the data stack's
\ depth (not its contents: deep changed that cell)
: deep dup 0= if 42 throw then 1- recurse ;
20 ' deep catch . depth . drop cr
\ a word that ends with too much taken from the stack, or too much left
: over-full 40 0 do i loop ; ' over-full catch . depth . cr
: lots 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 ; ' lots catch . depth . cr
\ an error in EVALUATE inside CATCH: the line goes on afterwards
: ev s" 1 2 nosuchword" evaluate ; ' ev catch . ." after" cr
\ CATCH at the prompt, and inside a definition
: safe-div ['] / catch if drop drop 0 then ;
10 2 safe-div . 10 0 safe-div . cr
\ ABORT": nothing on a false flag; on a true one, -2 when caught (and no
\ message), the message when not
: check abort" it went wrong" 5 ;
0 check . ' check 1 swap catch . cr
1 check
\ uncaught: a THROW, and -1 THROW is ABORT (silent)
-99 throw
-1 throw
3 . cr
