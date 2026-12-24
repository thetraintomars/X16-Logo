# 8. Debugging and memory

Watching a program run, pausing it, and looking after memory.

## Watching

### TRACE
`TRACE "name` · `TRACE [names]`
Reports each call of the procedure with its inputs, and what it
outputs. Traced variables report each MAKE.

```logo
to double :n
op :n * 2
end
```

```logo
trace "double
print double 3
```
```text
( double 3 )
double outputs 6
6
```

### UNTRACE
`UNTRACE "name`
Stops tracing it.

### STEP
`STEP "name`
Shows each line of the procedure before running it, and waits for
Return.

### UNSTEP
`UNSTEP "name`
Stops stepping it.

### TRACEDP, TRACED?, STEPPEDP, STEPPED?
`TRACEDP "name` · `STEPPEDP "name`
TRUE if the procedure is traced, or stepped.

```logo
trace "fd
print tracedp "fd
```
```text
true
```

### TRACED, STEPPED
`TRACED` · `STEPPED`
Contents lists of what is traced or stepped. (Library.)

## Pausing

### PAUSE
`PAUSE`
In a procedure, gives a prompt named after it, such as `fact?`,
where you can look at and change its variables.
`make "erract [pause]` pauses wherever a mistake happens.

```logo
to fact :n
if :n = 3 [pause]
if :n = 0 [op 1]
op :n * fact :n - 1
end
```

### CONTINUE, CO
`CONTINUE` · `CONTINUE value`
Carries on after PAUSE. A value given is what PAUSE outputs.

## Timing

### TIMEIT
`TIMEIT [instructions]` · `(TIMEIT [instructions] times)`
Runs the instructions, then prints the seconds they took. With
times, it runs them that often and prints the time each too.
(Library.)

```logo
timeit [repeat 100 [ignore 2 * 3]]
```

## Memory

### NODES
`NODES`
How many nodes are free: the space left for lists and words.

```logo
print nodes > 0
```
```text
true
```

### RECYCLE, GC
`RECYCLE` · `GC`
Frees the space nothing uses any more. Logo does this by itself when
it runs low; doing it first avoids a pause later in a game.

```logo
recycle
```
