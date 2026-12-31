# 15. Files and disk

Saving and loading programs, folders, and reading and writing files
of your own. File names can include a folder: `LOGOLIB/ARC.LG`. A name
can be up to 248 characters long, counting SETPREFIX's folder and its
`/`: the X16's DOS takes 255 in all, with what Logo adds to say how a
file is opened. (The x16emu emulator, when a folder of your computer is
its SD card, `-fsroot`, takes fewer: 73 to write a file, 79 to read
one. With an SD card image, `-sdcard`, it takes all 248.)

Logo never fills the SD card: it stops writing 64 KB short, because
writing to a full card can damage files already on it. SAVE and the
editor check first, and leave a file as it was if the new one won't
fit: `Not enough room on the card for snow.lg`. A file you write
yourself that runs out of room is cut short, and CLOSE says so. Any
other failed write is reported too, never skipped silently.

## Programs

### SAVE
`SAVE "name` · `(SAVE "name "quiet)`
Saves every procedure, variable and property list POALL would
print. If they won't fit on the card, the file is left as it was.

```logo norun
save "snow.lg
```

### SAVEL
`SAVEL contents "name`
Saves only those procedures, variables and property lists; like
SAVE, it leaves the file as it was if they won't fit. (Library.)

### LOAD
`LOAD "name` · `(LOAD "name "quiet)`
Reads a file: defines its procedures and runs its other lines. A
line can be at most 510 characters; a longer one stops LOAD with
`Line 12 is too long`, giving its number. EDITFILE opens such a file
whole, so the line can be split there, or FIXLINES splits them all.

```logo norun
load "kitdemo.lg
```

### FIXLINES
`FIXLINES "name` · `(FIXLINES "name n)`
Splits every line of the file longer than 250 characters (or n, from
20 to 250) at a space, ending each part but the last with `~` and
indenting the rest by 2, so LOAD and the editor's keys can read it.
In a comment, the rest goes on a new line starting with `;`. A space
inside `|bars|` or after `\` is never split. Shorter lines stay as
they were, and the file is only written if a line was split. A line
with 255 characters and no space stops it, with the file unchanged.
If the card fills while it writes the file back, it says the fixed
copy is in `name.tmp`. (Library.)

```logo norun
fixlines "houses
```

### STARTUP.LG
A file called STARTUP.LG next to LOGO.PRG is loaded before the first
prompt.

## Folders

### ROOM
`ROOM`
How many KB can still be written to the card: what is free, less the
64 KB Logo keeps. 0 means nothing more can be written. In a folder on
another computer (the emulator's) there is no limit, and ROOM gives
the largest integer, 2147483647.

```logo norun
if room < 100 [print [Nearly full]]
```

### DIR
`DIR` · `(DIR "pattern)`
Prints the folders, ending in `/`, and files. A pattern can use `*`
and `?`.

```logo norun
(dir "*.lg)
```

### FILES, DIRS
`FILES` · `(FILES "pattern)` · `DIRS`
The files, or the folders, as sorted lists.

### FILEP
`FILEP "name`
TRUE if the file is there to read. (Library.)

```logo
print filep "no.such.file
```
```text
false
```

### CHOOSE.FILE
`CHOOSE.FILE prompt` · `(CHOOSE.FILE prompt "true)`
Lets the user pick a file from a list, and outputs its name, or the
empty word for Esc. With `"true`, a new name can be typed.
(Library.)

### ERASEFILE, ERF
`ERASEFILE "name` · `(ERASEFILE "name "quiet)`
Deletes a file. If there's no such file, it says `File name isn't
there`, so a mistyped name is noticed; with `"quiet` it says nothing
(UCBLogo's ERASEFILE is always quiet). A file in a cartridge's
built-in library can't be erased: ERASEFILE says it's in the
cartridge's library, which can't be changed. With `"quiet` it says
nothing here either, and the cartridge's copy stays.

### SETPREFIX, PREFIX
`SETPREFIX "folder` · `PREFIX`
Makes file names relative to a folder; `setprefix []` for none. A
name starting with `/` isn't in it. In Logo with Forth, Forth's file
words use the folder too.

## Reading and writing

Up to 6 files can be open. READLIST and the other readers read the
SETREAD file; PRINT and the others write to the SETWRITE file.

### OPENWRITE, OPENAPPEND
`OPENWRITE "name` · `OPENAPPEND "name`
Open a file to write, from the start or on the end.

```logo
openwrite "notes.tmp
setwrite "notes.tmp
print [hello there]
setwrite []
close "notes.tmp
```

### OPENREAD
`OPENREAD "name`
Opens a file to read.

```logo
openread "notes.tmp
setread "notes.tmp
show readlist
setread []
close "notes.tmp
erasefile "notes.tmp
```
```text
[hello there]
```

### OPENUPDATE
`OPENUPDATE "name`
Opens a file to read and write, at its end.

### SETREAD, SETWRITE
`SETREAD "name` · `SETWRITE "name`
Read from, or write to, an open file. `[]` goes back to the
keyboard or the screen.

### READER, WRITER
`READER` · `WRITER`
The file being read, or written; `[]` for none.

### EOFP, EOF?
`EOFP`
TRUE at the end of the file being read.

### READPOS, WRITEPOS, SETREADPOS, SETWRITEPOS
`READPOS` · `SETREADPOS n`
The position in the file, in bytes from 0, and moving it.

### CLOSE, CLOSEALL
`CLOSE "name` · `CLOSEALL`
Close a file, or all of them. If writing it failed, it says so after
closing it: `cut.txt was cut short: the card is nearly full`, or
`Couldn't write all of cut.txt`. CLOSEALL closes them all first.

### ALLOPEN
`ALLOPEN`
The files open.

### DRIBBLE, NODRIBBLE
`DRIBBLE "name` · `NODRIBBLE`
Copies everything typed and shown into a file, until NODRIBBLE.
