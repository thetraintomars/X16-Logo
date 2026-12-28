\ files.fs: the File Access word set, on the emulated SD card
\ leftovers from an earlier run go first (their iors don't matter)
s" FT1.TXT" delete-file drop s" FT2.TXT" delete-file drop s" FT3.FS" delete-file drop
\ CREATE-FILE WRITE-LINE WRITE-FILE CLOSE-FILE
variable fid
s" FT1.TXT" w/o create-file . fid !
s" first line" fid @ write-line . s" second" fid @ write-line . s" third, no end" fid @ write-file .
fid @ close-file . cr
\ FILE-STATUS: there, and not
s" FT1.TXT" file-status . drop s" NOSUCH.TXT" file-status . drop cr
\ OPEN-FILE READ-LINE to the end: the last line has no end, then flag false
create lbuf 80 allot
s" FT1.TXT" r/o open-file . fid !
: show-lines begin lbuf 80 fid @ read-line drop while lbuf swap type ." |" repeat drop ;
show-lines cr
fid @ file-size . d. fid @ close-file . cr
\ READ-FILE, FILE-POSITION, REPOSITION-FILE (again after reading to the end)
s" FT1.TXT" r/o open-file drop fid !
lbuf 5 fid @ read-file . . lbuf 5 type space fid @ file-position . d.
6. fid @ reposition-file . lbuf 4 fid @ read-file drop lbuf swap type cr
lbuf 80 fid @ read-file . . 0. fid @ reposition-file . lbuf 5 fid @ read-file drop lbuf swap type cr
fid @ close-file .
\ a short line: READ-LINE with less room than the line gives it in parts
s" FT1.TXT" r/o open-file drop fid ! lbuf 4 fid @ read-line . . . lbuf 4 type
lbuf 80 fid @ read-line . . . lbuf 6 type fid @ close-file . cr
\ R/W: read and write the same file
s" FT1.TXT" r/w open-file . fid ! 0. fid @ reposition-file . s" FIRST" fid @ write-file .
0. fid @ reposition-file . lbuf 80 fid @ read-line . . . lbuf 10 type fid @ close-file . cr
\ READ-LINE with no room: still a line there; R/W reads stop at the end
s" FT1.TXT" r/w open-file drop fid ! lbuf 0 fid @ read-line . . .
lbuf 80 fid @ read-file . . lbuf 80 fid @ read-file . . lbuf 80 fid @ read-line . . .
fid @ file-position . d. fid @ file-size . d. cr
\ RESIZE-FILE: longer (0s at the end), then shorter (copied), the place kept
5. fid @ reposition-file . 40. fid @ resize-file . fid @ file-size . d. fid @ file-position . d.
8. fid @ resize-file . fid @ file-size . d. fid @ file-position . d.
0. fid @ reposition-file drop lbuf 80 fid @ read-file . . lbuf 8 type fid @ close-file . cr
\ RENAME-FILE DELETE-FILE, and their errors
s" FT1.TXT" s" FT2.TXT" rename-file . s" FT1.TXT" file-status . drop s" FT2.TXT" file-status . drop
s" FT2.TXT" delete-file . s" FT2.TXT" delete-file . s" NOSUCH.TXT" r/o open-file . drop cr
\ INCLUDED, INCLUDE, REQUIRED, REQUIRE: a file of Forth, with a REFILL in it
s" FT3.FS" w/o create-file drop fid !
s" : from-file 42 ; 1 2 +" fid @ write-line drop
s" : read-next refill drop source type ; read-next" fid @ write-line drop
s" .( this line was read by REFILL)" fid @ write-line drop
s" source-id 0> ." fid @ write-line drop
s" ( a comment that goes on" fid @ write-line drop
s" over two lines ) .( after the comment)" fid @ write-line drop
fid @ close-file drop
s" FT3.FS" included . from-file . cr
include FT3.FS . cr
s" FT3.FS" required ." (not again)" require FT3.FS ." (nor this)" cr
\ SAVE-INPUT and RESTORE-INPUT in a file: back to an earlier line
s" FT3.FS" w/o create-file drop fid !
s" variable t2 0 t2 !" fid @ write-line drop
s" save-input" fid @ write-line drop
s" .( again) 1 t2 +! t2 @ 2 < [if] restore-input drop [then]" fid @ write-line drop
s" .( done)" fid @ write-line drop
fid @ close-file drop s" FT3.FS" included cr
\ errors: a missing file, and an error inside an included file closes it
s" NOSUCH.FS" included
s" FT3.FS" w/o create-file drop fid ! s" 1 nosuchword 2" fid @ write-line drop fid @ close-file drop
s" FT3.FS" included
s" FT3.FS" r/o open-file . close-file . cr
-38 throw
' include-file catch . cr
s" FT3.FS" delete-file . cr
