# 4. Your own commands: procedures

So far you've typed every instruction yourself. To draw ten squares,
you'd type `repeat 4 [fd 60 rt 90]` ten times. It would be easier if
Logo had a command called `square`.

It doesn't, but you can teach it one. A new command that you write is
called a **procedure**.

## Teaching Logo a word

Type these three lines:

```logo
to square
repeat 4 [fd 60 rt 90]
end
```

After `to square`, the prompt changes to `>`: Logo isn't running these
lines, it's remembering them as the instructions for `square`. `end`
finishes the procedure, and Logo says `square defined`.

Now `square` is a command, just like `fd`:

```logo
cs
square
rt 45
square
```

You can use it inside `repeat`, too:

```logo
cs
repeat 8 [square rt 45]
```
<!-- picture: eight-squares -->

![eight squares turned round a point](img/eight-squares.png)

## Procedures made of procedures

Once Logo knows `square`, you can use it to teach it bigger things.
Here's the house from chapter 2, built from two procedures:

```logo
to triangle
repeat 3 [fd 60 rt 120]
end
```

```logo
to house
square
fd 60 rt 30
triangle
lt 30 bk 60
end
```

```logo
cs
house
```
<!-- picture: house -->

![a house made of a square and a triangle](img/house.png)

The last line of `house`, `lt 30 bk 60`, puts the turtle back where it
started, facing the same way. That's a good habit: a procedure that
tidies up after itself is easy to use in other procedures. Now a whole
street is easy:

```logo
to street
repeat 4 [house pu rt 90 fd 75 lt 90 pd]
end
```

```logo
cs
pu setxy -150 -40 pd
street
```
<!-- picture: street -->

![four houses in a row](img/street.png)

`setxy -150 -40` moves the turtle to the left of the screen first, so
the street fits. (It's explained in [chapter 8](08-where.md).)

This is how big programs are made: small procedures that each do one
thing, put together into bigger ones.

## Changing a procedure: the editor

To change a procedure, use `edit`:

```logo norun
edit "square
```

(The `"` before `square` tells Logo you mean the word *square*, not
"run square".)

The screen changes to the **editor**, showing the procedure:

```text
to square
repeat 4 [fd 60 rt 90]
end
```

Move around with the arrow keys and type to change things. When you're
done:

- **F2** saves your changes and goes back to the prompt.
- **F10** (or Esc) goes back without changing anything.
- **F1** shows the help for the word the cursor is on. Press a key to
  go back to your text.

You can also write a new procedure in the editor: `edit "star` opens it
with `to star` and `end` ready for you to fill in.

To see a procedure without changing it, use `po`, short for
**printout**:

```logo
po "house
```

## Editing everything at once

Once you have several procedures, it's handy to see them all together,
the way a program looks in a file. `edps`, short for **edit
procedures**, opens every procedure you've written in the editor, one
after another:

```logo norun
edps
```

Change any of them, add new ones anywhere in the text, then press
**F2**. Logo defines everything that's there. A procedure you delete
from the text isn't erased, though; use `erase "name` for that.

To open just a few, give `edit` a list of their names:

```logo norun
edit [square house]
```

`editall` (or its short name `edall`) opens everything Logo is
keeping: your procedures, then your variables as `make` lines, then
any property lists (chapter 20). Change a `make` line and press F2,
and the variable changes too.

## Saving your work

Procedures are forgotten when you turn the X16 off. To keep them, save
them in a file:

```logo norun
save "houses
```

That saves every procedure you've written into a file called `houses`
on the SD card. Next time, bring them back with:

```logo norun
load "houses
```

`dir` lists the files on the card.

The procedures from each chapter of this guide are saved like this in
the `examples/guide` folder. For example, this loads this chapter's:

```logo norun
load "examples/guide/04-procedures.lg
```

## Things to try

- Write a procedure `tri` that draws a triangle pointing down.
- Write `flower`, which repeats `square` with a turn so it goes all the
  way round.
- Write `tree`: a rectangle for the trunk, with a triangle or a circle
  on top. Then write `forest`.
- Add a door and a window to `house`. Use `edit "house`.
