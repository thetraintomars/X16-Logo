\ dos.fs: the file system's words over x16-kit/dos: a folder made with
\ DOS", files in it, its listings (sorted, folders first and marked),
\ CD in and out, a pattern with a folder, the drive's answers
: mk ( addr u -- ) w/o create-file throw close-file throw ;
: wipe ( -- ) \ DT and what is in it gone (x16emu's PC folder: S:* erases one)
  dos" CD:DT" dos-status 0= if dos" S:A.TXT" dos" S:B1.FS" dos" S:B22.FS" dos" RD:SUB"
  dos" CD:.." dos" RD:DT" then ;
wipe dos" MD:DT" dos-status . cr
cd DT
s" B1.FS" mk s" B22.FS" mk s" A.TXT" mk dos" MD:SUB"
dir cr files cr dirs cr dir" B?.FS" cr
cd .. dir" DT/A*" cr
: in-a-word dir" DT/B2*" ; in-a-word cr
dos" XYZZY" dos-status . dos-message type cr
:noname s" NOSUCH" (cd) ; catch . cr
wipe dos-status . dos-message type cr
