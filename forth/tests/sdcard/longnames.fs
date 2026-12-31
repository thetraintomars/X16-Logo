\ longnames.fs: file names up to 248 characters (2026-12-31), as the
\ X16's DOS takes 255 in all with "@:" and ",S,W": writing, reading,
\ FILE-POSITION after reading to the end (the file opened again by its
\ long name), RESIZE-FILE shorter (copied back over it), RENAME-FILE and
\ FILE-STATUS with two long names, DELETE-FILE; 248, then 249
create nm 260 allot  create nm2 260 allot  variable fid
variable ln  variable lb
\ a name of n characters in buf: c n-4 times, then .TXT
: longname ( n c buf -- buf n )
  lb !  >r ln !
  lb @ ln @ 4 - r> fill
  s" .TXT" drop  lb @ ln @ + 4 -  4 move
  lb @ ln @ ;
200 char A nm longname nip . cr
200 char A nm longname w/o create-file . fid !
s" hello" fid @ write-line .
fid @ close-file . cr
200 char A nm longname r/o open-file . fid !
pad 80 fid @ read-line . . pad swap type cr
pad 80 fid @ read-line . . . cr
fid @ file-position . d. cr
fid @ close-file . cr
200 char A nm longname r/w open-file . fid !
2 0 fid @ resize-file .
fid @ file-size . d. cr
fid @ close-file .
200 char A nm longname r/o open-file . fid !
pad 80 fid @ read-line . . pad swap type cr
fid @ close-file . cr
200 char A nm longname delete-file . cr
120 char C nm longname w/o create-file . close-file .
120 char C nm longname 120 char D nm2 longname rename-file .
120 char D nm2 longname file-status . drop
120 char C nm longname file-status . drop
120 char D nm2 longname delete-file . cr
248 char E nm longname w/o create-file . close-file .
248 char E nm longname file-status . drop
248 char E nm longname delete-file . cr
249 char F nm longname w/o create-file . drop cr
