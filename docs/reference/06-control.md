# 6. Control

Choosing, repeating and running instructions. A condition is TRUE or
FALSE; instructions to run are given in a list.

## Choosing

### IF
`IF tf [instructions]` · `(IF tf [then] [else])`
Runs the instructions if the condition is TRUE. With brackets round
the whole, a second list runs when it is FALSE.

```logo
make "x 5
if :x > 3 [print "big]
(if :x > 9 [print "huge] [print "not])
```
```text
big
not
```

### IFELSE
`IFELSE tf [then] [else]`
Runs the first list if TRUE, the second if FALSE. Can output a value.

```logo
make "x 2
ifelse :x > 3 [pr "big] [pr "small]
print ifelse :x = 2 ["two] ["other]
```
```text
small
two
```

### CASE
`CASE value [[[choices] instructions] ... [else instructions]]`
Runs the clause whose list has the value. A choice can output.

```logo
make "x 2
print case :x [
  [[1 2] "small]
  [else "big]
]
```
```text
small
```

### COND
`COND [[[test] instructions] ... [else instructions]]`
Runs the first clause whose test is TRUE.

```logo
make "x -3
print cond [
  [[:x < 0] "neg]
  [else "pos]
]
```
```text
neg
```

### TEST, IFTRUE, IFT, IFFALSE, IFF
`TEST tf` · `IFTRUE [list]` · `IFFALSE [list]`
TEST remembers a condition; IFTRUE and IFFALSE run their list
depending on it.

```logo
test 3 > 2
iftrue [print "yes]
iffalse [print "no]
```
```text
yes
```

## Repeating

### REPEAT
`REPEAT count [instructions]`
Runs the instructions that many times.

```logo
repeat 3 [type "ho]
print "
```
```text
hohoho
```

### REPCOUNT
`REPCOUNT`
Which time round REPEAT or FOREVER is: 1, 2, 3 ...

```logo
repeat 3 [print repcount]
```
```text
1
2
3
```

### FOREVER
`FOREVER [instructions]`
Runs the instructions over and over, until STOP, OUTPUT or the STOP
key.

```logo
to ticks
forever [
  if repcount > 3 [stop]
  type repcount
]
end
```

```logo
ticks
print "
```
```text
123
```

### FOR
`FOR [var start end] [instructions]` · `FOR [var start end step] [...]`
Counts the variable from start to end, running the instructions
each time.

```logo
for [i 1 5] [type :i]
print "
for [i 10 0 -5] [print :i]
```
```text
12345
10
5
0
```

### WHILE, UNTIL
`WHILE [test] [instructions]` · `UNTIL [test] [instructions]`
Run the instructions as long as the test is TRUE, or until it is
TRUE. The test comes first, so they may not run at all.

```logo
make "n 0
while [:n < 3] [make "n :n + 1]
print :n
```
```text
3
```

### DO.WHILE, DO.UNTIL
`DO.WHILE [instructions] [test]` · `DO.UNTIL [instructions] [test]`
Like WHILE and UNTIL, but the instructions run once before the
first test.

```logo
make "n 5
do.until [make "n :n + 1] [:n > 0]
print :n
```
```text
6
```

## Running

### RUN
`RUN [instructions]` · `RUN "name`
Runs a list as instructions. Outputs what they output, if anything.
A word runs the procedure of that name, with no inputs: FOREACH can
run a list of procedures that way.

```logo
make "move [fd 10 rt 90]
run :move
print run [3 + 4]
```
```text
7
```

```logo
to hello
print "hello
end
to goodbye
print "goodbye
end
```

```logo
foreach [hello goodbye] [run ?]
```
```text
hello
goodbye
```

### RUNRESULT
`RUNRESULT [instructions]`
Runs the list. Outputs `[value]` if it output a value, or `[]` if
not.

```logo
show runresult [3 + 4]
show runresult [make "q 1]
```
```text
[7]
[]
```

### WAIT
`WAIT 60ths`
Waits that many 60ths of a second: `wait 60` is one second. WHEN
handlers still run meanwhile.

```logo
wait 30
```

### TIMER, RESETTIMER, RESETT
`TIMER` · `RESETTIMER`
The seconds since Logo started or RESETTIMER was last used.

```logo
resettimer
print timer < 1
```
```text
true
```

### TAG, GOTO
`TAG "name` · `GOTO "name`
Inside a procedure, GOTO carries on from that TAG.

```logo
to loop3
localmake "n 0
tag "top
make "n :n + 1
type :n
if :n < 3 [goto "top]
print "
end
```

```logo
loop3
```
```text
123
```

### BYE
`BYE`
Leaves Logo.

## Errors

### CATCH
`CATCH "tag [instructions]`
Runs the instructions. A THROW of that tag stops them, and CATCH
outputs the thrown value. `catch "error [...]` catches mistakes.

```logo
print catch "found [(throw "found 5)]
catch "error [print 1 / 0]
print "carried.on
```
```text
5
carried.on
```

### THROW
`THROW "tag` · `(THROW "tag value)`
Jumps back to the CATCH with that tag. `throw "toplevel` goes back
to the prompt.

### LASTERROR
`LASTERROR`
Prints the last error message again, with the line it happened on.
Handy when the message has scrolled away. Errors caught by CATCH
don't count. (Ours.)

```logo
to half :n
print :n / 0
end
```
```logo error
half 8
```
```logo
lasterror
```
```text
/ doesn't like 0 as input  in half
[print :n / 0]
```

### ERROR
`ERROR`
After `catch "error`, what went wrong:
`[number message procedure line]`.

```logo
catch "error [print 1 / 0]
show error
```
```text
[4 / doesn't like 0 as input [] []]
```
