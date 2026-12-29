\ turtle2.fs: FILLED, LABEL and TELL, over x16-kit/gfx and x16-kit/turtle.
\ Each picture's checksum is X16 Logo's for the same drawing on a PC
\ (the twin, forth/tests/turtle2.lg): the same code draws both
: ud. <# #s #> type space ;
\ FILLED: a square, then a star (even-odd: its middle stays empty)
: sq 4 0 do 80 fd 90 rt loop ;
cs penpaint 4 setpc 5 ' sq filled screen-checksum ud. cr
: star 5 0 do 100 fd 144 rt loop ;
cs 2 setpc 6 ' star filled screen-checksum ud. cr
\ LABEL: text at the turtle, the turtle not moved
cs 3 setpc s" hello" label 90 rt 60 fd s" X16" label screen-checksum ud. pos . . cr
\ FILLED across WRAP's edges, as one shape
: tri 3 0 do 300 fd 120 rt loop ;
cs 30 seth 9 ' tri filled screen-checksum ud. cr
\ TELL: two turtles, each its own place and heading
cs 2 tell 90 rt 50 fd 1 tell 30 fd 2 tell 45 lt 20 fd screen-checksum ud. cr
2 tell pos . . heading . 1 tell who . pos . . cr
\ errors: no such turtle; too many moves for FILLED; a bad colour
: try ( xt -- ) catch . ;
:noname 33 tell ; try
: many 200 0 do 1 fd 1 rt loop ; :noname 3 ['] many filled ; try
:noname 256 ['] sq filled ; try cr
textscreen cr
