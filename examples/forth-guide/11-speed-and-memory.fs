\ The words from the Forth guide's chapter 11-speed-and-memory
\ (docs/forth-guide/11-speed-and-memory.md; made by tools/check_forth_guide.py)

: now ( -- seconds )  time&date 2drop 2drop 60 * + ;

: timed ( xt n -- )  now >r  0 do dup execute loop drop  now r> - . ." seconds" cr ;

variable count
create table 10 cells allot

: count-to ( n -- )  0 count !  0 do 1 count +! loop ;

40000 far-buffer: big

256 160 * constant map-size
map-size far-buffer: world
: tile ( x y -- fa )  256 * +  0 world d+ ;

: wall ( y -- )  256 0 do  5 i 2 pick tile far-c!  loop drop ;

32 constant name-size
100 name-size * far-buffer: names
: name ( n -- fa )  name-size * 0 names d+ ;
2variable spot
: name! ( addr len n -- )
  name spot 2!  31 min
  dup spot 2@ far-c!
  >r 0 spot 2@ 1 m+ r> far-move ;
: name@ ( n -- addr len )
  name 2dup far-c@ >r  1 m+ pad 0 r@ far-move  pad r> ;
