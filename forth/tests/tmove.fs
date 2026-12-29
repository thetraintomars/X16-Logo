\ tmove.fs: turtles that move by themselves (SETSPEED, SETVELOCITY),
\ over x16-kit/sprite's motion task. Timing varies, so only what it
\ can't change is printed: under FENCE at 600 steps a second (10 pixels a
\ frame) a turtle stops in one place, its sprite whole on the screen,
\ and a straight trail's pixels are X16 Logo's for the same line (its
\ checksums: forth/tests/tmove.lg)
: ud. <# #s #> type space ;
: stopped ( -- ) begin speed 0= until ;
\ right, its trail drawn while it moves (here: as SPEED is asked)
cs fence 90 seth 600 setspeed speed . velocity . . cr
stopped pos . . speed . velocity . . screen-checksum ud. cr
\ up, by SETVELOCITY; the trail drawn while MS waits
cs 0 600 setvelocity 500 ms pos . . screen-checksum ud. cr
\ the pen up: no trail
cs pu 600 0 setvelocity stopped pos . . screen-checksum ud. pd cr
\ SETSPEED turns with the turtle; SETVELOCITY doesn't
cs wrap 100 setspeed 90 rt velocity . . speed . 0 setspeed speed . cr
0 100 setvelocity 90 rt velocity . . speed . 0 0 setvelocity cr
\ two turtles: the second moves, the first stays
cs fence 2 tell 600 setspeed 1 tell speed . 2 tell stopped pos . . 1 tell pos . . cr
\ dots: 5 SETTRAIL puts one every 5 frames (50 steps): at x 210, 260,
\ 310, where SETPIXEL puts the same three pixels
cs fence 90 seth 5 settrail 600 setspeed stopped screen-checksum 2dup ud.
cs 0 settrail 210 120 1 setpixel 260 120 1 setpixel 310 120 1 setpixel
screen-checksum 2dup ud. d= . cr
\ too fast
: try ( xt -- ) catch . ;
:noname 7621 setspeed ; try :noname 0 -8000 setvelocity ; try :noname 256 settrail ; try cr
wrap textscreen cr
