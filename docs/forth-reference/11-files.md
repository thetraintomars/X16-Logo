# 11. Files and the SD card

A file is opened, giving a *file id*, then read or written, then
closed. Most file words also give an *io result*: 0 if it worked,
another number if not (-38: no such file). Names are as the SD card
has them; capitals are usual. A name, with any folder in it, can be up
to 248 characters long (the X16's DOS takes 255 in all, with what X16
Forth adds); a longer one is an io result of -37. RENAME-FILE's two
names together can be up to 248. (The x16emu emulator with a folder as
its SD card, `-fsroot`, takes only 73 characters to write a file, 79 to
read one; with an SD card image, `-sdcard`, all 248.)

## Reading Forth from files

### `INCLUDE`
`INCLUDE name ( -- )`
Reads a file of Forth and runs it, a line at a time, as if typed.

In Logo with Forth the name is in Logo's SETPREFIX folder, as
FORTHLOAD's is, unless it starts with `/`; it takes one of the six
open files, as OPEN-FILE.

### `INCLUDED`
`INCLUDED ( addr u -- )`
INCLUDE with the name as a string.

In Logo with Forth, as INCLUDE.

### `REQUIRE` `REQUIRED`
`REQUIRE name ( -- )` · `REQUIRED ( addr u -- )`
INCLUDE, unless the file has been included already.

### `INCLUDE-FILE`
`INCLUDE-FILE ( fid -- )`
Runs the rest of a file already open.

## Opening and closing

### `R/O` `W/O` `R/W` `BIN`
`R/O ( -- mode )` · `W/O ( -- mode )` · `R/W ( -- mode )` · `BIN ( mode -- mode )`
What a file is opened for: reading, writing, both. BIN (for files of
bytes, not lines) changes nothing on the X16.

### `CREATE-FILE`
`CREATE-FILE ( addr u mode -- fid ior )`
Makes a new file, or empties one that is there, and opens it.

### `OPEN-FILE`
`OPEN-FILE ( addr u mode -- fid ior )`
Opens a file that is there.

In Logo with Forth: Forth's and Logo's open files share the six
there can be, so with six open in all OPEN-FILE gives a nonzero ior.
Every file word's names are in Logo's SETPREFIX folder (the folder
counts towards the 248 characters), unless they start with `/`.

### `CLOSE-FILE`
`CLOSE-FILE ( fid -- ior )`
Closes it.

```forth
0 value fid
s" NOTE.TXT" w/o create-file . to fid
s" one line" fid write-line .
fid close-file .
```
```text
0
0
0
```

## Lines and bytes

### `WRITE-LINE` `READ-LINE`
`WRITE-LINE ( addr u fid -- ior )` · `READ-LINE ( addr max fid -- u flag ior )`
Write a string and a new line; read the next line into addr (at most
max characters), flag false when there was none left.

```forth
create buf 80 allot
s" NOTE.TXT" r/o open-file . to fid
buf 80 fid read-line . . buf swap type
fid close-file .
```
```text
0
0 -1 one line
0
```

### `WRITE-FILE` `READ-FILE`
`WRITE-FILE ( addr u fid -- ior )` · `READ-FILE ( addr u fid -- u2 ior )`
Write u bytes; read up to u bytes, u2 how many there were.

### `FILE-POSITION` `REPOSITION-FILE`
`FILE-POSITION ( fid -- ud ior )` · `REPOSITION-FILE ( ud fid -- ior )`
Where the next byte is read or written, as a double; go to a place.

### `FILE-SIZE` `RESIZE-FILE`
`FILE-SIZE ( fid -- ud ior )` · `RESIZE-FILE ( ud fid -- ior )`
How long the file is; make it that long.

```forth
s" NOTE.TXT" r/o open-file . to fid
fid file-size . d.
fid close-file .
```
```text
0
0 9
0
```

### `FLUSH-FILE`
`FLUSH-FILE ( fid -- ior )`
Makes sure what was written is on the card.

## Whole files

### `FILE-STATUS`
`FILE-STATUS ( addr u -- x ior )`
Is the file there (ior 0)?

```forth
s" NOTE.TXT" file-status nip .
s" NONE.TXT" file-status nip 0= .
```
```text
0
0
```

### `RENAME-FILE` `DELETE-FILE`
`RENAME-FILE ( addr1 u1 addr2 u2 -- ior )` · `DELETE-FILE ( addr u -- ior )`
Rename the first name to the second; erase a file.

```forth
s" NOTE.TXT" s" OLD.TXT" rename-file .
s" OLD.TXT" delete-file .
```
```text
0
0
```

## The card's folders

### `DIR` `FILES` `DIRS`
`DIR ( -- )` · `FILES ( -- )` · `DIRS ( -- )`
X16 Forth's own: list the folder's folders (each with a /) and files,
sorted; only the files; only the folders.

### `DIR"`
`DIR" pattern" ( -- )`
DIR of the names that match: `?` any one character, `*` the rest.
The pattern may start with a folder.

### `CD`
`CD name ( -- )`
Goes into a folder: `CD ..` up one, `CD //` the top.

### `DOS` `DOS"`
`DOS ( addr u -- )` · `DOS" command" ( -- )`
Sends a command to the SD card's DOS: `DOS" MD:GAMES"` makes a folder,
`DOS" C:NEW.FS=OLD.FS"` copies a file.

### `DOS-STATUS` `DOS-MESSAGE`
`DOS-STATUS ( -- n )` · `DOS-MESSAGE ( -- addr u )`
The answer to the last command: its number (0 OK, 20 and up an error)
and its text.

## The editor

### `EDIT`
`EDIT name ( -- )`
X16 Forth's own: edits a file (a new one if there is none) full
screen. F2 saves and leaves; F10 or Esc leaves without saving; F1
HELP on the word at the cursor (on a space or an empty line, the
editor's keys); F8 saves, leaves and INCLUDEs it; F9 saves under
another name.

### `EDIT-F1` `EDIT-F7` `EDIT-F8` `EDIT-F9`
`EDIT-F1 ( -- )` · `EDIT-F7 ( -- )` · `EDIT-F8 ( -- )` · `EDIT-F9 ( -- )`
DEFER words that those keys run; IS changes them.

### `EDIT-SAVE` `EDIT-DONE` `EDIT-FILE` `EDIT-RENAME` `EDIT-MESSAGE` `EDIT-LINE` `EDIT-WORD`
`EDIT-SAVE ( -- )` · `EDIT-DONE ( -- )` · `EDIT-FILE ( -- addr u )` · `EDIT-RENAME ( addr u -- )` · `EDIT-MESSAGE ( addr u -- )` · `EDIT-LINE ( -- n )` · `EDIT-WORD ( -- addr u )`
For an EDIT-Fn word: save the text, leave after this key, the file's
name, change it, a message on the status line, the cursor's line, the
word at the cursor (in PAD; u is 0 if it is on none).

```forth norun
: where ( -- )
  edit-line 0 <# #s s" Line " holds #> edit-message ;
' where is edit-f7
```
