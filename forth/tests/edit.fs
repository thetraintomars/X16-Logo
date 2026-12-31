\ edit.fs: EDIT over x16-kit/edit (made by make_edit_test.py: its keys
\ are raw key codes between the lines)
s" T1.FS" delete-file drop
\ a new file: typed, F2 saves it
edit T1.FS
: sq dup * ;‰
s" T1.FS" included 7 sq . cr
\ again: a line more, then F8 saves, leaves and INCLUDEs it
edit T1.FS
: cube dup sq * ;Œ
3 cube . cr
\ F1 on a word: HELP on it (the test's card has no help files, so it
\ says so), then a key goes back to the text; on an empty line, the keys
edit T1.FS
… … 
.s cr
\ F10 leaves without saving; F7 says it has no use, and editing goes on
edit T1.FS
junkˆmore junk
s" T1.FS" included 2 cube . cr
\ a function key's word of one's own: the cursor's line, then done
: where edit-line . edit-file type edit-done ;  ' where is edit-f9
edit T1.FS

cr
\ F9's own action again: save as a new name (asked for), then F10
' (edit-saveas) is edit-f9
edit T1.FS
T2.FS

s" T2.FS" included 4 cube . cr
s" T2.FS" delete-file . cr
\ a name too long for EDIT-RENAME (248 characters at most)
: long edit-file drop 249 edit-rename ; ' long catch . cr
s" T1.FS" delete-file . cr
