\ graphics2.fs: SETXOR FILLRECT LABELAT FILLPOLY, x16-kit/gfx's fast
\ parts; each checked against another way of drawing the same pixels
: ud. <# #s #> type space ;
: sum screen-checksum ;
lores
\ FILLRECT: the same as a LINE a row (corners either way)
clean 60 40 10 10 20 fillrect sum
clean : rows 41 10 do 10 i 60 i 20 line loop ; rows sum d= . cr
\ SETXOR: a line twice takes itself away; a pixel too
clean true setxor 0 0 100 50 7 line 0 0 100 50 7 line 5 5 9 setpixel 5 5 9 setpixel false setxor sum ud. cr
\ ... and with it off again, LINE paints
0 0 100 50 7 line 0 0 100 50 7 line sum 0= swap 0= and . cr
\ LABELAT: the same as LABEL with the turtle there (the turtle's pixel 160 120)
clean s" Hello" 160 120 15 labelat sum
clean pu home 15 setpc s" Hello" label sum d= . cr
\ FILLPOLY: a square is a rectangle (its bottom row and right column: the
\ even-odd fill's edges count down to just above the bottom)
create pts 50 , 50 , 90 , 50 , 90 , 80 , 50 , 80 ,
clean pts 4 33 fillpoly sum
clean 50 50 90 79 33 fillrect sum d= . cr
\ a star, even-odd: x16-kit/gfx's own test's (its picture 6 has it too)
create star 160 , 80 , 199 , 200 , 96 , 126 , 224 , 126 , 121 , 200 ,
clean star 5 9 fillpoly sum ud. cr
\ mistakes: too many points, a colour too big
: try ( xt -- ) catch . ;
:noname pts 129 9 fillpoly ; try :noname 0 0 5 5 256 fillrect ; try cr
textscreen cr
