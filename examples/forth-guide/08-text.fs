\ The words from the Forth guide's chapter 08-text
\ (docs/forth-guide/08-text.md; made by tools/check_forth_guide.py)

: dashes ( n -- )  0 ?do [char] - emit loop cr ;

: alphabet ( -- )  [char] Z 1+ [char] A do i emit loop cr ;

: greeting ( -- addr len )  s" Good morning" ;

create name-buf 20 allot
variable name-len
: name! ( addr len -- )  20 min dup name-len !  name-buf swap move ;
: name@ ( -- addr len )  name-buf name-len @ ;

: pet ( -- addr len )  s" cat" ;

create line 40 allot
: ask-name ( -- )  ." What is your name? " line 40 accept  line swap name! ;
: hello ( -- )  ." Hello, " name@ type ." !" cr ;

: column ( -- )  6 1 do i i * i * 6 .r cr loop ;

: .bin ( n -- )  base @ swap  2 base !  .  base ! ;

: .2 ( n -- )  0 <# # # #> type ;
: mm:ss ( seconds -- )  60 /mod .2 [char] : emit .2 ;
