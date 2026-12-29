\ turtle.fs: the turtle words, over x16-kit/turtle. Each picture's
\ checksum is X16 Logo's for the same drawing on a PC (the twin,
\ forth/tests/turtle.lg): the same engine draws both
: ud. <# #s #> type space ;
\ a star; the turtle back home
: star 5 0 do 100 forward 144 right loop ; star screen-checksum ud. pos . . heading . cr
\ a circle of 360 small steps closes
cs 7 setpc : circle 360 0 do 1 fd 1 rt loop ; circle screen-checksum ud. pos . . heading . cr
\ WRAP across the edges, then WINDOW, and FENCE refusing
cs 30 seth : zig 8 0 do 400 fd 97 rt loop ; zig screen-checksum ud. pos . . cr
cs window 5 setpc 60 seth 500 fd 170 rt 700 fd screen-checksum ud. cr
fence home 300 fd
xcor . ycor . cr
wrap
\ the pen: up, PENREVERSE twice leaves nothing, PENERASE
cs pu 50 50 setxy pd 9 setpc penreverse : oct 8 0 do 50 fd 135 rt loop ; oct oct screen-checksum ud. cr
penpaint 60 fd penerase 180 rt 30 fd screen-checksum ud. pendown? . pencolor . cr
\ where to: TOWARDS and DISTANCE
home 0 100 towards . 100 0 towards . -100 -100 towards . 3 4 distance . -30 40 distance . cr
\ the turtle shown and hidden
shown? . ht shown? . st shown? . cr
\ FLOOD (Logo's FILL: FILL is Core's): a square filled from inside;
\ FILLAT outside it
cs penpaint 4 setpc : sq 4 0 do 80 fd 90 rt loop ; sq pu 45 rt 20 fd pd 12 setpc flood screen-checksum ud.
10 10 77 fillat screen-checksum ud. cr
\ 640x480: the turtle home at the new size
penpaint hires pos . . 100 fd screen-checksum ud. lores textscreen
256 setpc
