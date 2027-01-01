\ SNOW.FS: the snow falling, for chapter 55

\ FALL ( addr n -- ) moves n flakes, from the table at addr, down a
\ pixel: x then y for each flake, a cell each
: fall ( addr n -- )
  0 do
    dup @  over cell+ @        \ this flake's x and y
    2dup 0 setpixel            \ rubbed out
    1+ dup 240 = if drop 0 then
    tuck 7 setpixel            \ drawn again, a pixel down
    over cell+ !               \ its new y into the table
    2 cells +                  \ on to the next flake
  loop drop ;
