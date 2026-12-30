\ The words from the Forth guide's chapter 16-sprites
\ (docs/forth-guide/16-sprites.md; made by tools/check_forth_guide.py)

create ball 256 allot
create widths 6 c, 10 c, 12 c, 14 c, 14 c, 16 c, 16 c, 16 c,
: ball-row ( y -- )  dup widths + c@  ( y w )
  16 over - 2/  rot 16 * + ball +  swap 7 fill ;
: make-ball ( -- )  ball 256 erase  16 0 do i ball-row loop ;

ball 256 sprite-load constant ball-image
