\ sprites.fs: the sprite words, over x16-kit/sprite. Motion runs in the
\ 60 Hz task, so only what timing can't change is printed: where FENCE
\ stops a sprite, the velocity BOUNCE turns round, the flags
: ud. <# #s #> type space ;
\ images: a solid 16x16 of colour 7 and one of colour 9, into VRAM
create solid 256 allot  solid 256 7 fill
create other 256 allot  other 256 9 fill
solid 256 sprite-load dup . constant img1
other 256 sprite-load dup . constant img2 cr
\ a sprite whole, then a thing at a time, read back
img1 16 16 2 sprite  40 50 2 sprite-at  2 sprite-pos . . cr
-20 300 2 sprite-at 2 sprite-pos . . 40 50 2 sprite-at cr
img2 16 16 3 sprite  32 8 3 sprite-size  4 3 sprite-bpp  8 3 sprite-bpp  2 3 sprite-flip  5 3 sprite-palette
1 3 sprite-depth 3 sprite-hide 3 sprite-show cr
\ collisions: by boxes, then VERA's (the masks of the two that meet)
img1 16 16 4 sprite  48 58 4 sprite-at
2 4 sprite-overlap? . 2 3 sprite-overlap? . 2 sprite-hit . 4 sprite-hit . cr
3 2 sprite-mask 6 4 sprite-mask sprite-hits drop 100 ms sprite-hits . cr
200 200 4 sprite-at 100 ms sprite-hits drop 100 ms sprite-hits . 2 sprite-hit . cr
\ velocity: pixels a second, read back
100 -50 5 sprite-velocity 5 sprite-velocity@ . . 0 0 5 sprite-velocity 5 sprite-velocity@ . . cr
\ FENCE in 320x240: the whole sprite stays on, so it stops at 300 (its
\ right column 315 + 10 would pass 319)
lores sprite-fence  img1 16 16 6 sprite  300 100 6 sprite-at  600 0 6 sprite-velocity
: stopped ( n -- ) begin dup sprite-stopped? until drop ;
6 stopped 6 sprite-pos . . 6 sprite-stopped? . cr
\ BOUNCE: off the bottom it turns round
sprite-bounce  img1 16 16 7 sprite  100 200 7 sprite-at  0 300 7 sprite-velocity
: bounced ( n -- ) begin dup sprite-bounced? until drop ;
7 bounced 7 sprite-velocity@ . . 7 sprite-bounced? . cr
0 0 7 sprite-velocity
\ WINDOW: anywhere, but it stops past 8191
sprite-window  -7620 0 8 sprite-velocity 8 stopped 8 sprite-stopped? . cr
\ only sprites 1-32 move; a size VERA lacks; no room for more images
: try ( xt -- ) catch . ;
:noname 1 1 40 sprite-velocity ; try
:noname img1 12 16 9 sprite ; try
:noname solid 10000 sprite-load drop ; dup try try cr
sprite-reset 2 sprite-pos . . solid 256 sprite-load . cr
\ the turtle's shapes: PUTSH and GETSH, 16 rows of 16 colours
create sh 256 allot  sh 256 erase  3 sh 17 + c!  200 sh 255 + c!
sh 5 putsh  5 setshape shape .  create back 256 allot  back 5 getsh
back 17 + c@ . back 255 + c@ . back 16 + c@ .  0 setshape shape . cr
textscreen cr
