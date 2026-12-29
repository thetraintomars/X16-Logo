\ fastpixel.fs: fx16.s's fast SETPIXEL and PIXEL against the C ones: interpreted SETPIXEL and PIXEL go
\ through the C (forth_x16_word), compiled ones through fx16.s
lores
: fset ( x y c -- ) setpixel ;  : fget ( x y -- c ) pixel ;
\ set by C, read fast; set fast, read by C
0 0 1 setpixel 255 1 2 setpixel 256 2 3 setpixel 319 3 4 setpixel 63 239 5 setpixel 319 239 6 setpixel
0 0 fget . 255 1 fget . 256 2 fget . 319 3 fget . 63 239 fget . 319 239 fget . cr
1 1 9 fset 200 2 10 fset 300 3 11 fset 257 238 12 fset 7 237 13 fset
1 1 pixel . 200 2 pixel . 300 3 pixel . 257 238 pixel . 7 237 pixel . cr
\ the neighbours untouched, off the screen 0 and left alone
0 1 fget . 2 1 fget . 255 2 fget . 320 0 fget . 0 240 fget . -1 5 fget . 5 -1 fget . cr
320 0 7 fset 0 240 7 fset -1 0 7 fset 64 239 fget . 0 0 fget . cr
\ a colour past 255: the C's error; SETXOR: the C's way (XOR)
:noname 5 5 300 fset ; catch . 1 setxor 1 1 9 fset 1 1 pixel . 0 setxor cr
