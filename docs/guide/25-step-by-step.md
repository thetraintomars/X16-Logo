# 25. Step by step

TRACE shows what goes into a procedure and what comes out. Sometimes
you need to see more: what happens *inside*, one line at a time, or
what's in the boxes halfway through. Logo has three tools for that:
STEP, PAUSE and CONTINUE.

## STEP: one line at a time

`step` marks a procedure so that it stops before each of its lines,
shows the line, and waits for you to press Return:

```logo
to flag
fd 60
repeat 4 [fd 20 rt 90]
bk 60
end
```

```logo norun
step "flag
flag
```

```text
[fd 60]
[repeat 4 [fd 20 rt 90]]
[bk 60]
```

After each line appears, look at the screen: the turtle hasn't done
that line yet. Press Return and it does. This is a good way to see
which line draws which part of a picture, or which line a program
gets stuck on.

`unstep "flag` takes the mark away again, and `stepped` lists the
procedures that are being stepped.

STEP works on the lines of the procedure itself. The procedures it
uses run at full speed, unless you step them too:
`step [flag square]`.

## PAUSE: stop and look around

Put `pause` in a procedure, and when Logo gets to it, it stops and
gives you a prompt *inside the procedure*. The prompt shows the
procedure's name instead of a plain `?`. From there you can type any
instruction, and it can see the procedure's inputs and local boxes:

```logo
to spiral :size
if :size > 100 [stop]
if :size = 50 [pause]
fd :size rt 90
spiral :size + 10
end
```

```logo
cs
spiral 10
```
<!-- input: show :size -->
<!-- input: show heading -->
<!-- input: co -->

```text
Pausing...
spiral? show :size
50
spiral? show heading
0
spiral? co
```

`:size` would be "size has no value" at the normal `?` prompt, because
it belongs to `spiral`. At the `spiral?` prompt it's there to look at.

The lines after `spiral?` are what you type. `co` (short for
`continue`) carries on from where the procedure paused.

## Changing things while paused

You can do more than look. Anything you type at the pause prompt
really happens: you can move the turtle, or put a new value in a box,
and the rest of the procedure uses it:

```logo
cs
spiral 10
```
<!-- input: make "size 100 -->
<!-- input: co -->

```text
Pausing...
spiral? make "size 100
spiral? co
```
<!-- picture: spiral-changed -->

![A small square spiral, then one long line where the size jumped to 100](img/spiral-changed.png)

The first four sides are 10, 20, 30 and 40 steps. At the pause the
size was 50, and we changed it to 100: the fifth side is 100 steps,
and the next size, 110, is past the stop rule. This is a quick way to
ask "what would happen if this value were different?" without
changing the program.

## Pausing an operation

PAUSE works in operations too:

```logo
to average :a :b
localmake "sum :a + :b
pause
output :sum / 2
end
```

```logo
print average 3 4
```
<!-- input: show :sum -->
<!-- input: co -->

```text
Pausing...
average? show :sum
7
average? co
3.5
```

## Pausing when something looks wrong

A PAUSE that always happens gets tiresome. Put it inside an IF that
watches for the case you're interested in:

```logo norun
if :size < 0 [pause]
if emptyp :list [pause]
if :score > 100 [print [score too big!] pause]
```

The program runs at full speed until the strange thing happens, then
stops right there, with all the boxes as they were.

## Ctrl+C and the STOP key

When a program runs much longer than it should, press **Ctrl+C** (or
the STOP key on an X16 keyboard). Logo stops the program and goes back
to the `?` prompt. That's often the first clue to a missing stop rule:
a procedure that should have finished, but didn't.

## Things to try

1. Step through a procedure from part 1 that draws a picture with
   several parts. Before each line runs, say what you think it will
   draw.
2. Put `pause` in the middle of a REPEAT in a procedure, for example
   `repeat 5 [fd 30 rt 72 pause]`. What does `repcount` say at each
   pause? (Type `show repcount`.)
3. Add a pause to chapter 24's broken `total` when the list is empty,
   and look at the input. Then type `co` until it finishes.
4. In `spiral`, pause at 50 and change the turtle's heading with
   `rt 45` before continuing. What happens to the rest of the spiral?
