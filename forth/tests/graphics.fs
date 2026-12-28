\ graphics.fs: the graphics words, over x16-kit/gfx
: ud. <# #s #> type space ;
\ 320x240: lines in solid colours, a pixel; the checksum is the one the
\ kit gives on a PC for the same picture (2571075661)
lores res .
: fan 320 0 do i 0 319 i - 239 i 20 / 1+ line 20 +loop ; fan 5 5 77 setpixel
screen-checksum ud. cr
5 5 pixel . 0 0 pixel . -1 0 pixel . 160 120 pixel . cr
\ CLEAN clears the drawing: a blank screen's checksum is 0
clean screen-checksum ud. cr
\ 640x480: the four solid colours (2851138232 on a PC)
hires res .
: fan2 480 0 do 0 i 639 479 i - i 30 / 4 mod 240 + line 30 +loop ; fan2 600 10 243 setpixel
screen-checksum ud. 600 10 pixel . cr
\ SETPALETTE PALETTE: percent in, percent back (16 levels)
5 100 50 0 setpalette 5 palette . . . cr
\ SETHIRESCOLORS SETDITHER: the four come from these entries
1 2 3 4 sethirescolors 0 setdither -1 setdither ." colours set" cr
\ SETRES, and its errors
320 setres res . 640 setres res . cr
100 setres
5 5 300 setpixel
0 101 0 0 setpalette
textscreen ." back to text" cr
