\ The words from the Forth guide's chapter 12-pictures
\ (docs/forth-guide/12-pictures.md; made by tools/check_forth_guide.py)

: dots ( y -- )  320 0 do i over 2 setpixel 4 +loop drop ;
: rows ( -- )  60 20 do i dots 8 +loop ;

: fan ( -- )  320 0 do 0 0 i 239 i 16 / 1+ line 8 +loop ;

create roof 60 , 120 , 160 , 40 , 260 , 120 ,
