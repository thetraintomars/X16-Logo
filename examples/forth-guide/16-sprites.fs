\ The words from the Forth guide's chapter 16-sprites
\ (docs/forth-guide/16-sprites.md; made by tools/check_forth_guide.py)

create ball 256 allot
create widths 6 c, 10 c, 12 c, 14 c, 14 c, 16 c, 16 c, 16 c,
              16 c, 16 c, 16 c, 14 c, 14 c, 12 c, 10 c, 6 c,
: ball-row ( y -- )  dup widths + c@  ( y w )
  16 over - 2/  rot 16 * + ball +  swap 7 fill ;
: make-ball ( -- )  ball 256 erase  16 0 do i ball-row loop ;

ball 256 sprite-load constant ball-image

create berry 256 allot
: colour ( char -- c )
  dup [char] . = if drop 0 exit then
  dup [char] 9 > if [char] a - 10 + else [char] 0 - then ;
: row ( addr len y -- )
  16 * berry +  swap 0 do  over i + c@ colour  over i + c!  loop  2drop ;

berry 256 sprite-load constant berry-image

: swatch ( x colour -- )  >r  dup 200 rot 20 + 220  r> fillrect ;

create grabbed 256 allot
: grab ( x y -- )
  16 0 do  16 0 do
    over i + over j + pixel   grabbed j 16 * + i + c!
  loop loop  2drop ;

grabbed 256 sprite-load constant box-image

0 value fid
: save-image ( addr name-addr name-len -- )
  w/o create-file abort" Can't write it" to fid
  256 fid write-file abort" Can't write it"
  fid close-file drop ;
: load-image ( addr name-addr name-len -- )
  r/o open-file abort" Can't open it" to fid
  256 fid read-file abort" Can't read it" drop
  fid close-file drop ;
create berry2 256 allot
