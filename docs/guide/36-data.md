# 36. Organising data

Every program keeps information somewhere. A good arrangement makes
the program short and clear; a poor one makes every procedure fight
it. This chapter shows five arrangements and a job each one suits:
stacks, queues, lists of records, trees, and files you can jump around
in. Then it explains how a procedure can change data that isn't its
own.

## Stacks: last in, first out

A stack is like a pile of plates. You put plates on top and take them
off the top, so the last one in is the first one out. PUSH puts a thing
on a stack, and POP takes the top thing off and outputs it. Both take
the *name* of a variable that holds a list:

```logo
make "plates []
push "plates "red
push "plates "blue
push "plates "green
show :plates
show pop "plates
show :plates
```

```text
[green blue red]
green
[blue red]
```

### An undo button

Stacks are how programs remember what to undo. Every time the turtle
moves, this program pushes the instruction that would *reverse* the
move. Undoing pops the latest one and runs it with the pen erasing:

```logo
make "undo.list []

to go :steps
forward :steps
push "undo.list list "back :steps
end

to turn :angle
right :angle
push "undo.list list "left :angle
end

to undo
if emptyp :undo.list [print [Nothing to undo.] stop]
penerase
run pop "undo.list
penpaint
end
```

```logo
clearscreen
go 80 turn 90 go 80 turn 90 go 80 turn 90 go 80
undo undo undo
```
<!-- picture: undo -->

The last three moves are undone: two sides of the square and the turn
between them. Undoing more times than there were moves is safe: the
empty stack says so.

## Queues: first in, first out

A queue is a line of people waiting. QUEUE adds to the back, and
DEQUEUE takes from the front:

```logo
make "line []
queue "line "Ada
queue "line "Bob
queue "line "Cy
show dequeue "line
show :line
```

```text
Ada
[Bob Cy]
```

Queues suit anything that takes turns. This plays a list of notes in
the order they were added, however many there are:

```logo
to play.all :name
if emptyp thing :name [stop]
tone dequeue :name 10
play.all :name
end
```

```logo norun
make "tune []
foreach [262 294 330 349 392] [queue "tune ?]
play.all "tune
```

`thing :name` is the value of the variable whose name is in `:name`,
since PLAY.ALL is given the name, as QUEUE and DEQUEUE are.

## Records: lists that belong together

A record is a group of facts about one thing. Chapter 20 used property
lists for this. Another way is a list per record, with the facts always
in the same order, and a list of all the records:

```logo
make "class [[Ada 11 92] [Bob 12 78] [Cy 11 85] [Dee 12 96]]

to name.of :r
output first :r
end

to age.of :r
output item 2 :r
end

to score.of :r
output item 3 :r
end
```

Naming the parts with little procedures means the rest of the program
says `score.of ?`, not `item 3 ?`, and if the order ever changes only
those procedures need to change.

Now everything from chapters 33 to 35 works on the class:

```logo
show map "name.of :class
show map "name.of filter [(age.of ?) = 11] :class
show reduce "sum map "score.of :class
show map "name.of (sort :class [(score.of ?1) > (score.of ?2)])
```

```text
[Ada Bob Cy Dee]
[Ada Cy]
351
[Dee Ada Cy Bob]
```

The last line lists the class from the top score down.

## Trees: sorted as they grow

A list has a first item and the rest. A *tree* has an item and two
smaller trees: one with everything smaller, one with everything
bigger. An empty list is an empty tree. So `[5 [3 [] []] [8 [] []]]`
is 5, with 3 on the smaller side and 8 on the bigger side.

Adding a number means going left or right until there's an empty
space:

```logo
to tree.add :n :tree
if emptyp :tree [output (list :n [] [])]
if :n < first :tree [output (list first :tree tree.add :n item 2 :tree item 3 :tree)]
output (list first :tree item 2 :tree tree.add :n item 3 :tree)
end

to tree.from :list
localmake "tree []
foreach :list [make "tree tree.add ? :tree]
output :tree
end
```

```logo
show tree.from [5 3 8]
show tree.from [5 3 8 1 4 9]
```

```text
[5 [3 [] []] [8 [] []]]
[5 [3 [1 [] []] [4 [] []]] [8 [] [9 [] []]]]
```

Reading the tree back, smaller side first, then the middle, then the
bigger side, gives the numbers in order:

```logo
to tree.list :tree
if emptyp :tree [output []]
output (sentence tree.list item 2 :tree first :tree tree.list item 3 :tree)
end
```

```logo
show tree.list tree.from [5 3 8 1 4 9]
```

```text
[1 3 4 5 8 9]
```

Finding a number in a tree only follows one path down, which is much
quicker than checking every item of a long list. Writing `tree.has` is
one of the things to try.

## Files you can jump around in

A file is normally read from the start to the end. If every record in
the file is the same length, you can work out where record 3 starts
and jump straight there. That's how programs keep large tables on a
disk without loading them all.

Each record here is 11 characters: a name padded with dots to 9, then a
two-digit score.

```logo
to pad :word :size
if (count :word) >= :size [output :word]
output pad word :word ". :size
end

to save.scores :file :records
openwrite :file
setwrite :file
foreach :records [type pad first ? 9 type last ?]
setwrite []
close :file
end
```

```logo
save.scores "scores.dat [[Ada 92] [Bob 78] [Cy 85]]
```

The records start at 0, 11 and 22. SETREADPOS jumps to a place in the
file and READPOS says where you are. READCHARS reads a set number of
characters:

```logo
to record :file :n
openread :file
setread :file
setreadpos (:n - 1) * 11
localmake "r readchars 11
setread []
close :file
output :r
end
```

```logo
show record "scores.dat 2
show record "scores.dat 3
```

```text
Bob......78
Cy.......85
```

OPENUPDATE opens a file for reading and writing at once, so a record
can be changed where it is. This gives Bob a new score without
rewriting the rest of the file:

```logo
to new.score :file :n :score
openupdate :file
setwrite :file
setwritepos (:n - 1) * 11 + 9
type :score
setwrite []
close :file
end
```

```logo
new.score "scores.dat 2 81
show record "scores.dat 2
```

```text
Bob......81
```

The score must still be two digits. A three-digit score would run into
the next record, which is the price of fixed-size records.

## Changing data from inside a procedure

PUSH and QUEUE change a variable without outputting anything. How does
a procedure change data that belongs to someone else? It depends on
what the data is, and Logo has four answers.

### An array is shared

A procedure given an array gets that same array, not a copy. So
`setitem` inside the procedure changes the array everywhere:

```logo
to zero.first :a
setitem 1 :a 0
end
```

```logo
make "counts {5 6 7}
zero.first :counts
show :counts
```

```text
{0 6 7}
```

Two names can share one array outside procedures too. After `make
"copy :counts`, `copy` and `counts` are two names for one array, so a
`setitem` on either changes both. For a real copy, make a new array
from its items: `listtoarray arraytolist :counts`.

### A list is never changed

`fput`, `lput`, `butfirst` and the other list operations never change
the list they're given. They build a new one. So this procedure
changes nothing outside itself:

```logo
to drop.first :l
make "l butfirst :l
end
```

```logo
make "pets [cat dog fish]
drop.first :pets
show :pets
```

```text
[cat dog fish]
```

`make "l` changes the procedure's own box `l`. The caller's `pets`
still holds the old list. An input is a local box (chapter 12), and
`make` on an input never reaches the caller, even when the input is
an array. Only `setitem` changes the array itself.

To change a list, either OUTPUT the new list and let the caller
`make` it, or use the next answer.

### A word is never changed either

Words are like lists: `word`, `butfirst`, `uppercase` and the rest
make a new word and leave the old one alone. There's no command that
changes a word in place; `setitem` works only on arrays:

```logo
make "pet "cat
make "loud uppercase :pet
show :pet
show :loud
```

```text
cat
CAT
```

```logo error
setitem 1 :pet "b
```

```text
setitem doesn't like cat as input
```

Because no word or list can change, Logo can safely share one copy
between every name that holds it: `make "b :a` copies nothing, however
long the list is. Numbers never change either: `make "n :n + 1` puts
a new number in the box.

So, at a glance:

| What | Can it change? |
|---|---|
| a word or a number | never: you get a new one |
| a list | no, by ordinary commands (`.setfirst` and `.setbf` can, below) |
| an array | yes, with `setitem` (and `mdsetitem`), and every name sharing it sees it |
| a variable | yes, with `make`: its box gets something new |
| a property list | yes, with `pprop` and `remprop` |

### Pass the name, not the value

This is what PUSH, QUEUE and PLAY.ALL do. The procedure is given the
*name* of a variable, with a quote. `thing` reads the variable, and
`make` with the name changes it:

```logo
to drop.first.of :name
make :name butfirst thing :name
end
```

```logo
drop.first.of "pets
show :pets
```

```text
[dog fish]
```

Note `make :name`, with a colon: it makes the variable whose name is
*in* `name`, which is `pets`.

### A procedure can see its caller's boxes

When Logo looks for a variable, it looks first in the procedure that's
running, then in the procedure that called it, and so on out to the
global variables. So a procedure can read and change a box that
belongs to whoever called it:

```logo
to add.one
make "total :total + 1
end

to count.three
localmake "total 0
add.one add.one add.one
print :total
end
```

```logo
count.three
```

```text
3
```

`add.one` has no `total` of its own, so it changes the one belonging
to `count.three`. This is called **dynamic scope**. It's handy, but
`add.one` can't be understood without knowing who calls it. OUTPUT,
or passing a name, says what's changing out loud.

### Coming from C or Haskell

- **C:** an array works like a pointer to its first element. The
  procedure and the caller see the same items, and assigning a new
  array to the input doesn't reach the caller. A list is a value:
  there's no `&` to pass one by reference, and passing the name
  takes its place. Dynamic scope has no C equivalent. C looks a name
  up in the code around it (where the procedure is written), and
  Logo looks it up among the procedures running at that moment
  (who called it).
- **Haskell:** lists are immutable, as in Haskell, and list
  operations share the parts they don't change. Arrays, `make` and
  `setitem` are side effects with no IO to mark them, so any
  procedure may have them.
- Logo also has `.setfirst`, `.setbf` and `.setitem`, which change a
  list in place. The dot warns that they're dangerous. Every name
  that shares the list sees the change, and a list typed inside a
  procedure is part of that procedure, so changing it changes the
  procedure. Use arrays when you need something to change in place.

## Bits: many yes-or-no facts in one number

A whole number is kept as 32 bits, each one on or off, so one number
can hold 32 yes-or-no facts. Say a game has four keys to find. Give
each key a bit of its own. Numbers written in binary, after a `%`,
show the bits one by one, with the first bit on the right:

```logo
make "red %0001
make "green %0010
make "blue %0100
make "gold %1000
make "keys 0
make "keys bitor :keys :blue
make "keys bitor :keys :red
print bin :keys
print bitand :keys :blue
print bitand :keys :green
```

```text
%101
4
0
```

BITOR turns bits on and leaves the others as they are, so after the
blue key and the red one, `keys` is `%101`. BIN writes a number in
binary, as you'd type it. BITAND keeps only the bits that are on in
both its inputs, so it picks out one key: 4 means the blue key is
there, 0 that the green one isn't. That makes a test:

```logo
to has.key :key
output (bitand :keys :key) <> 0
end
```

```logo
print has.key :blue
print has.key :gold
```

```text
true
false
```

To lose a key, BITNOT turns every bit over, so `bitnot :blue` has
every bit on except the blue key's, and BITAND with it turns off just
that one. BITXOR flips bits: on if they were off, off if they were on.

```logo
make "keys bitand :keys bitnot :blue
print bin :keys
make "keys bitxor :keys :gold
print bin :keys
```

```text
%1
%1001
```

ASHIFT moves the bits along: `ashift 1 3` is `%1000`, the fourth bit,
so the bit for key number n is `ashift 1 :n`, counting from 0.

Hex, after a `$`, is a shorter way to write bits: each hex digit is
four of them, so `$F0` is `%11110000`. The X16's memory addresses and
colours are usually written in hex, and HEX writes a number that way.
With a second input, in round brackets, both pad with zeros:

```logo
print hex 61440
print (hex 255 4)
print (bin 5 8)
print hex -1
```

```text
$F000
$00FF
%00000101
$FFFFFFFF
```

A negative number shows all 32 of its bits, and -1 has every one of
them on.

## Which one?

| You need | Use |
|---|---|
| to undo, or go back the way you came | a stack (PUSH, POP) |
| to take turns, first come first served | a queue (QUEUE, DEQUEUE) |
| facts about many things, to search and sort | a list of records |
| facts about a few named things | property lists (chapter 20) |
| things kept in order as they're added, and quick to find | a tree |
| more data than fits in memory, or changes saved straight away | a file of fixed-size records |
| many yes-or-no facts in one small number | bits (BITOR, BITAND) |

## Things to try

- Add a `pen.up` and `pen.down` to the undo program, each pushing the
  other.
- Write `tree.has :n :tree`, which outputs true if the number is in
  the tree, looking only down the one side it could be on.
- Store words in a tree instead of numbers, using BEFOREP instead of
  `<`. Then `tree.list` sorts words.
- Add a `find.score :file :name` that reads records one by one until
  the name matches. (At the end of the file, `readchars 11` gives
  something empty, so test it with `emptyp`.)
- Write `count.keys`, which outputs how many of the four keys are
  held, by testing each bit with `has.key`.
