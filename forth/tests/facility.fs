\ facility.fs: Facility (structures, keys, time) and the cheap Programming-Tools words
\ structures, with a nested one
begin-structure point field: p.x field: p.y cfield: p.tag end-structure
begin-structure line point +field l.from point +field l.to end-structure
point . line . 0 p.y . 0 p.tag . 0 l.to . 0 l.to p.y . cr
create ln line allot 3 ln l.from p.x ! 7 ln l.to p.y ! 65 ln l.to p.tag c!
ln l.from p.x @ . ln l.to p.y @ . ln l.to p.tag c@ emit cr
\ KEY? with no key waiting; EKEY>CHAR; EMIT?
key? . 65 ekey>char . . 200 ekey>char . . 145 ekey>char . . emit? . cr
\ MS returns; TIME&DATE's fields are in range (the clock's values vary)
10 ms 0 ms ." waited" cr
: in? ( n lo hi -- ) 1+ within . ;
time&date 1970 2100 in? 1 12 in? 1 31 in? 0 23 in? 0 59 in? 0 59 in? cr
\ AT-XY moves the cursor (the screen isn't in the captured output)
10 5 at-xy ." moved" cr
\ ? DUMP [DEFINED] [UNDEFINED]
variable q 1234 q ! q ? cr
create bytes 65 c, 66 c, 255 c, 0 c, 10 c, bytes 5 dump
[defined] dup . [undefined] dup . [defined] no-such-word . [undefined] no-such-word . cr
: dd [defined] q [if] ." q is there" [else] ." no q" [then] ; dd cr
\ SYNONYM: the same word, by another name (immediate ones too)
synonym plus + synonym my-if if
3 4 plus . : test-syn 1 my-if ." syn-if" then ; test-syn cr
\ AHEAD, CS-PICK, CS-ROLL
: ahead-test ahead ." skipped" then ." after" ; ahead-test cr
: my-again postpone again ; immediate
\ (IF's branch rolled under BEGIN, so AGAIN closes the loop and THEN the IF)
: cs-test 3 begin dup . 1- dup if [ 1 cs-roll ] my-again then drop ; cs-test cr
\ (the BEGIN copied: each UNTIL goes back to it; odd numbers to 5 are printed)
: pick-test 0 begin 1+ dup 2 mod [ 0 cs-pick ] until dup . dup 4 > until drop ; pick-test cr
\ N>R NR>
: nr-test 10 20 30 3 n>r 99 . nr> . . . . ; nr-test cr
