\ headers.fs: the word headers, kept in their own bank (HDR_BANK)
\ case doesn't matter, and the newest definition of a name wins
: Greet 1 . ;
greet GREET cr
: greet 2 . ;
greet cr
\ IMMEDIATE marks the newest word; ' and ['] find words
: now 7 . ; immediate
: uses now 8 . ;
uses cr
: sq dup * ;
5 ' sq execute . : usetick ['] sq execute ; 6 usetick . cr
\ the longest name is 31 characters; 32 is an error, and so is finding one
: abcdefghijklmnopqrstuvwxyz12345 31 . ;
abcdefghijklmnopqrstuvwxyz12345 cr
: abcdefghijklmnopqrstuvwxyz123456 32 . ;
variable abcdefghijklmnopqrstuvwxyz123456
abcdefghijklmnopqrstuvwxyz123456
' abcdefghijklmnopqrstuvwxyz123456
\ a definition cut short by an error is taken back, header and all
: half 2 / ;
: half nosuchword ;
10 half . cr
\ a word being defined can't be found until ; but RECURSE reaches it
: fact dup 1 > if dup 1- recurse * then ;
5 fact . cr
\ fill the table with long names (EVALUATE in a loop, so the first
\ "Too many words" stops it), and the words defined before still work
: fill 600 0 do s" variable longname_0000000000000000000000" evaluate loop ;
fill
4 sq . 5 fact . cr
greet abcdefghijklmnopqrstuvwxyz12345 cr
