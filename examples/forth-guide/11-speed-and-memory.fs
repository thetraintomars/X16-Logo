\ The words from the Forth guide's chapter 11-speed-and-memory
\ (docs/forth-guide/11-speed-and-memory.md; made by tools/check_forth_guide.py)

: now ( -- seconds )  time&date 2drop 2drop 60 * + ;

: timed ( xt n -- )  now >r  0 do dup execute loop drop  now r> - . ." seconds" cr ;

variable count
create table 10 cells allot

: count-to ( n -- )  0 count !  0 do 1 count +! loop ;

40000 far-buffer: big
