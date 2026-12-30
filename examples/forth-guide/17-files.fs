\ The words from the Forth guide's chapter 17-files
\ (docs/forth-guide/17-files.md; made by tools/check_forth_guide.py)

include SCORES.FS

0 value fid

create line 80 allot

: show-file ( addr len -- )
  r/o open-file abort" Can't open it" to fid
  begin line 80 fid read-line abort" Can't read it"
  while line swap type cr
  repeat drop
  fid close-file drop ;

: save-best ( n -- )
  s" BEST.FS" w/o create-file abort" Can't write" to fid
  0 <# #s #> fid write-line drop
  s" to best" fid write-line drop
  fid close-file drop ;
0 value best
