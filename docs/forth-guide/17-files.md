# Files and the SD card

The X16 keeps its files on an SD card. Chapter 3 used two of them: a
file of words made with `EDIT`, and `INCLUDE` to read it back. This
chapter is about the card itself: seeing what is on it, and programs
that write and read files of their own, to keep high scores, settings
or a game's levels.

## What's on the card

`DIR` lists the card's folders (each with a `/` after its name), then
its files, each in alphabetical order; `FILES` lists only the files,
`DIRS` only the folders. On the card this guide's examples ran on:

```forth file=SCORES.FS
\ SCORES.FS: an example file for INCLUDE
: hello ( -- )  ." Hello from a file!" cr ;
```

```forth
dir
```

```text
FORTH.BNK
FORTH.PRG
SCORES.FS
TEST.IN
```

(`TEST.IN` is the file the checker types these examples from.)
`DIR"` takes a pattern: `?` matches any one character, and `*` at the
end matches the rest of a name (only at the end: the drive stops
reading a pattern at its `*`):

```forth
dir" S*"
```

```text
SCORES.FS
```

`CD` folder goes into a folder, `CD ..` back out of it.

## INCLUDE again

`INCLUDE` name reads a file of Forth and does it, a line at a time,
just as if it had been typed:

```forth
include SCORES.FS
hello
```

```text
Hello from a file!
```

A file can `INCLUDE` other files, so a big program can be split into
parts: one file for the graphics words, one for the sound, one that
includes them both and starts the game.

## Writing a file

A program's own files use the Forth standard's file words. A file is
*opened*, giving a *file id* (a number standing for the open file),
then written or read, then *closed*. Most of these words also give an
*io result*: 0 if all went well, another number if not.

`CREATE-FILE` ( addr len mode -- fid ior ) makes a new file (or
replaces one), `WRITE-LINE` ( addr len fid -- ior ) writes a line to
it, and `CLOSE-FILE` ( fid -- ior ) closes it. The mode says what the
file is open for: `R/O` reading only, `W/O` writing only, `R/W` both.

```forth
0 value fid
s" NOTES.TXT" w/o create-file . to fid
s" first line" fid write-line .
s" second line" fid write-line .
fid close-file .
```

```text
0
0
0
0
```

All the zeros say each step worked. A file id is a number to keep, so
a `VALUE` (chapter 6) is a good place for it.

## Reading a file

`OPEN-FILE` ( addr len mode -- fid ior ) opens a file that is already
there, and `READ-LINE` ( addr max fid -- len flag ior ) reads its next
line into memory: len is how long the line was, and flag is false when
there was no line left to read.

```forth
create line 80 allot
s" NOTES.TXT" r/o open-file . to fid
line 80 fid read-line . . line swap type cr
fid close-file .
```

```text
0
0 -1 first line
0
```

A loop reads the whole file, until the flag says the end has come:

```forth
: show-file ( addr len -- )
  r/o open-file abort" Can't open it" to fid
  begin line 80 fid read-line abort" Can't read it"
  while line swap type cr
  repeat drop
  fid close-file drop ;
s" NOTES.TXT" show-file
```

```text
first line
second line
```

`ABORT"` (chapter 9) stops with a message if an io result isn't 0.

## Numbers in files

Files hold text, so a number is written as its digits: `<# #S #>`
(chapter 8) makes them. Turning digits back into a number is a job for
`>NUMBER`, but the simplest way to read numbers back is to write the
file as Forth, and `INCLUDE` it:

```forth
: save-best ( n -- )
  s" BEST.FS" w/o create-file abort" Can't write" to fid
  0 <# #s #> fid write-line drop
  s" to best" fid write-line drop
  fid close-file drop ;
0 value best
750 save-best
0 to best
include BEST.FS
best .
```

```text
750
```

`BEST.FS` holds the two lines `750` and `to best`: including it puts
750 on the stack and stores it in `BEST`. Forth itself is the file
format.

## DOS commands

`DOS"` sends a command to the SD card's drive, for what the words above
don't do: `S:name` erases a file, `R:new=old` renames one, `C:new=old`
copies one, `MD:name` and `RD:name` make and remove a folder.
`DOS-STATUS` gives the drive's answer as a number (0 or 1 all right, 20
and up a problem), `DOS-MESSAGE` the answer in words:

```forth
dos" S:NOTES.TXT"
dos-status .
dos-message type cr
```

```text
1
01, FILES SCRATCHED,00,00
```

"Scratched" is the drive's old word for erased.

## Things to try

1. Write a file of ten lines, the numbers 1 to 10 written out with `<#
   #S #>`, and read it back with `SHOW-FILE`.
2. Keep a list of high scores in a file as Forth (`CREATE` and `,`),
   and `INCLUDE` it at the start of a game.
3. Make a folder with `DOS" MD:GAME"`, `CD` into it, and save a file
   there.
4. What do `DOS-STATUS` and `DOS-MESSAGE` say after trying to erase a
   file that isn't there?
