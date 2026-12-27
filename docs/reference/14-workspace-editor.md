# 14. Workspace and editor

The workspace is everything you have defined: procedures, variables
and property lists. A contents list names some of them:
`[[procedures] [variables] [property lists]]`.

## Looking

### PO, PRINTOUT
`PO "name` · `PO [names]` · `PO contents`
Prints procedures as they were typed.

```logo
to sq
fd 10
end
```

```logo
po "sq
```
```text
to sq
fd 10
end
```

### POT, POTS
`POT "name` · `POTS`
Prints just the title lines.

```logo
pot "sq
```
```text
to sq
```

### POALL, POPS, PONS, POPLS
`POALL` · `POPS` · `PONS` · `POPLS`
Print everything, or every procedure, variable or property list.

```logo
make "x 5
pon "x
```
```text
Make "x 5
```

### PON, POPL
`PON "name` · `POPL "name`
Print some variables, or property lists. (Library.)

### PROCEDURES, NAMES, CONTENTS
`PROCEDURES` · `NAMES` · `CONTENTS`
What is defined: a list of procedures, a contents list of the
variables, and one of everything. PLISTS is in group 4.

```logo
show procedures
```
```text
[sq]
```

### PRIMITIVES
`PRIMITIVES`
Every built-in name, sorted.

```logo
print count primitives
```
```text
429
```

### LIBRARY
`LIBRARY`
The library's procedures, without loading them.

### LOGOPLATFORM, LOGOVERSION
`:logoplatform` · `:logoversion`
Variables Logo sets at start-up. `:logoplatform` is `X16`, so a
program can tell this Logo from UCBLogo, which sets it to the system
it runs on, such as `Darwin`. `:logoversion` is this Logo's version.
To check for one feature, PRIMITIVEP is often simpler:
`if primitivep "room [...]`.

```logo
print :logoplatform
```
```text
X16
```

### LOGO.CFG
Three parts of Logo are modules, which can be left out to give their
memory to the workspace:

- `sound`: NOTE, the voices and instruments, songs and drums. TONE,
  PLAY, QUIET and the other simple sounds of section 13 stay.
- `games`: turtles that move by themselves (SETSPEED, SETVELOCITY,
  SETTRAIL) and tiles (DEFTILE, SETTILE). WHEN stays, and so do
  TOWARDS and DISTANCE.
- `hires`: the 640 by 480 mode (HIRES, SETRES 640, SETHIRESCOLORS,
  SETDITHER). The screen is then always 320 by 240.

Everything is loaded unless a file called `LOGO.CFG`, beside
`LOGO.PRG`, says otherwise. A line of it starts with `leave` and names
the modules to leave out, such as `leave sound games`; a `;` starts a
comment. Logo says at start-up what it left out, and anything it
didn't understand in the file. A left-out module's primitives are
still primitives (PRIMITIVEP says true), but each one stops with
error 13: `note needs the sound module, which isn't loaded`. Each
code bank left out adds 8 KB to the workspace, up to its limit of
256 KB.

### UNLOADMODULE, LOADMODULE
`UNLOADMODULE "name` · `LOADMODULE "name`
Leave a module out while Logo runs, as LOGO.CFG does at start-up, or
load it again. UNLOADMODULE stops what the module is doing first: all
sound for `sound`; for `games`, the moving turtles, and the tiles are
cleared. `hires` can't be unloaded while the screen is 640 by 480: use
LORES first. A module loaded again starts afresh: its instruments,
patterns and tiles are gone. LOADMODULE needs the memory the module
gave the workspace. If the workspace is using it, LOADMODULE stops
with error 13 and the module stays out: starting Logo again always
loads it, unless LOGO.CFG leaves it out. Neither is an error for a
module that is already loaded, or already out.

```logo
unloadmodule "games
show modules
loadmodule "games
show modules
```
```text
[sound hires]
[sound games hires]
```

### MODULES
`MODULES`
The modules loaded, as a list.

### PROCEDUREP, PROCEDURE?, PRIMITIVEP, PRIMITIVE?, DEFINEDP, DEFINED?
`PROCEDUREP "name` · `PRIMITIVEP "name` · `DEFINEDP "name`
TRUE for any procedure, a built-in one, or one you defined.

```logo
print primitivep "fd
print definedp "fd
```
```text
true
false
```

### NAMELIST, PLLIST
`NAMELIST names` · `PLLIST names`
Contents lists of those variables, or property lists. (Library.)

## Erasing

### ERASE, ER
`ERASE "name` · `ERASE contents`
Forgets procedures. A built-in one you redefined comes back.

```logo
erase "sq
show procedures
```
```text
[]
```

### ERN, ERPL
`ERN "name` · `ERPL "name`
Forget a variable, or a property list.

### ERALL, ERPS, ERNS, ERPLS
`ERALL` · `ERPS` · `ERNS` · `ERPLS`
Forget everything, or every procedure, variable or property list.

## Burying

Buried things are left out of POALL, SAVE and ERALL.

### BURY, UNBURY
`BURY "name` · `BURY contents` · `UNBURY ...`
Bury procedures, or unbury them.

### BURIEDP, BURIED?
`BURIEDP "name`
TRUE if the procedure is buried.

### BURIED
`BURIED`
A contents list of everything buried.

### BURYALL, UNBURYALL, BURYNAME, UNBURYNAME
`BURYALL` · `BURYNAME "name`
Bury or unbury everything, or some variables. (Library.)

## The editor

### EDIT, ED
`EDIT "name` · `EDIT [names]` · `(EDIT)`
Opens procedures in the full-screen editor. F2 saves, Esc or F10
leaves without saving. `(EDIT)` opens the same again.

```logo norun
edit "sq
```

### EDPS
`EDPS`
Edits every procedure at once.

### EDITALL, EDALL
`EDITALL`
Edits procedures, variables and property lists together.

### EDN, EDNS, EDPL, EDPLS
`EDN "name` · `EDNS` · `EDPL "name` · `EDPLS`
Edit some or all of the variables, or property lists.

### EDITFILE
`EDITFILE "name`
Edits a text file itself, such as STARTUP.LG. F2 writes it back,
then loads it.

### EDITOR
Arrows, Home, End, PgUp and PgDn move; Tab indents by 2. A line can
be longer than the screen (the view scrolls sideways), but the editor
never wraps or splits it: Logo reads lines of up to 510 characters
(F2 says `Line too long` beyond that and keeps the text), and F1, F7,
F8 and F9 work on lines of up to 255. Split a line inside brackets or
with `~` at its end.

- F1: help on the word at the cursor.
- F2: save and leave.
- F3, F4, F5: cut, copy and paste lines.
- F6: find.
- F7: tidy the layout.
- F8: put a file in.
- F9: save the text as a file.
- F10 or Esc: leave without saving.

### EDIT.F1, EDIT.F7, EDIT.F8, EDIT.F9
`EDIT.F7 lines line`
Library procedures that do F1, F7, F8 and F9. Each takes the text
as a list of lines and the cursor's line, and outputs the new text.
Write your own to change what the key does.

## Help

### HELP
`HELP` · `HELP "name` · `HELP n`
Shows how to use a command. HELP alone lists the groups; HELP with a
number lists one group.

```logo norun
help "foreach
help 7
```
