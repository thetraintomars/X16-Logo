\ dirmany.fs: a listing past DIR's old 200 names: 300 files, sorted
\ (their names packed in banks from the allocator, heapsorted)
: fname ( n -- addr u ) 0 <# #s [char] F hold #> ;
: mk ( addr u -- ) w/o create-file throw close-file throw ;
: era ( n -- ) \ "S:Fn" (x16emu's PC folder: S: with a pattern erases one)
  fname dup >r pad 2 + swap move [char] S pad c! [char] : pad 1+ c! pad r> 2 + dos ;
: wipe ( -- ) dos" CD:DM" dos-status 0= if 300 0 do i era loop dos" CD:.." dos" RD:DM" then ;
wipe dos" MD:DM" cd DM
: mkall 300 0 do i fname mk loop ; mkall
files cd .. wipe dos-status . cr
