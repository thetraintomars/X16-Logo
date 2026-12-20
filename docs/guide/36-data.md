# 36. Organising data

Every program keeps information somewhere. A good arrangement makes
the program short and clear; a poor one makes every procedure fight
it. This chapter shows five arrangements and a job each one suits:
stacks, queues, lists of records, trees, and files you can jump around
in.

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

## Which one?

| You need | Use |
|---|---|
| to undo, or go back the way you came | a stack (PUSH, POP) |
| to take turns, first come first served | a queue (QUEUE, DEQUEUE) |
| facts about many things, to search and sort | a list of records |
| facts about a few named things | property lists (chapter 20) |
| things kept in order as they're added, and quick to find | a tree |
| more data than fits in memory, or changes saved straight away | a file of fixed-size records |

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
