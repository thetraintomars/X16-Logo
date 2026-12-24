# 5. Variables and procedures

Naming values, and writing procedures of your own.

## Variables

### MAKE
`MAKE "name value`
Gives the variable that value. Inside a procedure it changes the
nearest variable of that name: the procedure's own, its caller's, or
else a global one.

```logo
make "size 50
print :size
```
```text
50
```

### :
`:name`
The value of the variable. `:size` is short for `thing "size`.

### THING
`THING "name`
The value of the variable whose name is given, which can be worked
out while the program runs.

```logo
make "n "size
make "size 50
print thing :n
```
```text
50
```

### NAME
`NAME value "name`
MAKE with its inputs the other way round.

```logo
name 7 "days
print :days
```
```text
7
```

### LOCAL
`LOCAL "name` · `LOCAL [names]` · `(LOCAL "a "b ...)`
Makes variables that belong to this procedure only, and go when it
ends. Procedures it calls can see them.

```logo
to count.up
local "i
make "i 3
print :i
end
```

```logo
count.up
```
```text
3
```

### LOCALMAKE
`LOCALMAKE "name value`
LOCAL and MAKE in one.

```logo
to area :w :h
localmake "a :w * :h
output :a
end
```

```logo
print area 3 4
```
```text
12
```

### NAMEP, NAME?
`NAMEP "name`
TRUE if the variable has a value.

```logo
make "x 1
print namep "x
print namep "nothing.here
```
```text
true
false
```

### IGNORE
`IGNORE value`
Does nothing with its input: for an output you don't need.

```logo
ignore 3 + 4
```

## Procedures

### TO
`TO name :input1 :input2 ...` ... `END`
Starts a new procedure; END finishes it. Inputs can have a default,
`[:size 10]`, and the last can collect the rest, `[:more]`. A number
after the inputs says how many a plain call takes; with brackets
round the call, it can take more.

```logo
to square [:size 40]
repeat 4 [fd :size rt 90]
end
```

```logo
square
(square 80)
```

### END
`END`
Finishes a procedure begun with TO.

### OUTPUT, OP
`OUTPUT value`
Stops the procedure and hands the value back to whatever called it.

```logo
to double :n
output :n * 2
end
```

```logo
print double 21
```
```text
42
```

### STOP
`STOP`
Stops the procedure here, outputting nothing.

```logo
to countdown :n
if :n = 0 [stop]
print :n
countdown :n - 1
end
```

```logo
countdown 3
```
```text
3
2
1
```

### DEFINE
`DEFINE "name [[inputs] [line] [line] ...]`
Makes a procedure from a list, as a program can.

```logo
define "hi [[w] [print se "hi :w]]
hi "Sam
```
```text
hi Sam
```

### TEXT
`TEXT "name`
A procedure as the list DEFINE takes.

```logo
to hi :who
print :who
end
```

```logo
show text "hi
```
```text
[[who] [print :who]]
```

### FULLTEXT
`FULLTEXT "name`
A procedure exactly as typed: a word for each line, comments and
spaces kept.

### COPYDEF
`COPYDEF "newname "oldname`
Makes newname a copy of a procedure.

```logo
copydef "say "print
say "hi
```
```text
hi
```

### ARITY
`ARITY "name`
How many inputs a procedure takes: `[least usual most]`, with -1
for no limit.

```logo
show arity "sum
show arity "fd
```
```text
[0 2 -1]
[1 1 1]
```

### .MACRO, .DEFMACRO
`.MACRO name :inputs ...` · `.DEFMACRO "name [text]`
TO and DEFINE for a macro: a procedure whose output, a list of
instructions, runs in its caller's place. For experts.

### MACROP, MACRO?
`MACROP "name`
TRUE if the name is a macro.

### MACROEXPAND
`MACROEXPAND [call]`
The instructions a macro call would run, without running them.

### PREPARSE
`PREPARSE "name` · `PREPARSE [names]`
Gets procedures ready now instead of on their first call, so a game
doesn't pause when it first uses one.

```logo
to blip
fd 1
end
```

```logo
preparse procedures
```

## Library

### GLOBAL
`GLOBAL "name`
Does nothing here. It is kept so UCBLogo programs run. (Library.)

### `
`` `[list] ``
The list with `,[instructions]` replaced by what they output, and
`,@[instructions]` by its members. (Library.)

```logo
make "x 3
show `[a ,[:x * 2] ,@[list 1 2]]
```
```text
[a 6 1 2]
```
