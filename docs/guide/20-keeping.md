# 20. Keeping things

Variables hold one thing each, and they're forgotten when the X16 is
turned off. This chapter shows three ways to keep more: **arrays** for
numbered rows of things, **property lists** for facts about things,
and **files** for keeping things on the SD card.

## Arrays

An **array** is a row of numbered boxes. Curly brackets make one:

```logo
make "scores {10 25 7}
print item 2 :scores
```

```text
25
```

The big difference from a list is that you can change one box without
building a new array. `setitem` puts a new value in a box:

```logo
setitem 2 :scores 99
show :scores
```

```text
{10 99 7}
```

`array` makes an empty array of any size. Its boxes start empty:

```logo
make "board (array 9)
setitem 5 :board "X
show :board
```

```text
{[] [] [] [] X [] [] [] []}
```

That's a noughts and crosses board, with an X in the middle square.
Arrays are good for boards, grids and anything where you need to change
one item at a time quickly.

Arrays normally number their boxes from 1. Programmers often count from
0, and `(array 9 0)` makes one that does; `first` of an array tells you
its first number.

## Property lists

A **property list** keeps facts about a name: each fact is a
**property** with a **value**. `pprop` (put property) adds one, and
`gprop` (get property) reads it:

```logo
pprop "ada "born 1815
pprop "ada "job [mathematician and programmer]
pprop "grace "born 1906
pprop "grace "job [admiral and computer scientist]
print gprop "ada "born
print gprop "grace "job
```

```text
1815
admiral and computer scientist
```

`plist` shows all of a name's properties, and `remprop` removes one.
A property that was never set gives the empty list:

```logo
show plist "ada
show gprop "ada "pets
```

```text
[job [mathematician and programmer] born 1815]
[]
```

Property lists are a simple way to keep records: a name, and facts
about it. Here's a tiny phone book:

```logo
to add.phone :name :number
pprop "phone :name :number
end

to phone :name
make "number gprop "phone :name
ifelse emptyp :number [print sentence [I don't know] :name] [print :number]
end
```

```logo
add.phone "mum 5551234
add.phone "pizza 5559876
phone "pizza
phone "zoo
```

```text
5559876
I don't know zoo
```

## Files

Everything so far disappears when the X16 is turned off. To keep it,
write it to a **file** on the SD card. Writing takes four steps:

1. `openwrite` creates the file (replacing one with the same name).
2. `setwrite` sends everything `print`, `type` and `show` would print
   into the file instead of onto the screen.
3. Print what you want to keep.
4. `setwrite []` sends printing back to the screen, and `close` closes
   the file.

```logo
openwrite "scores.txt
setwrite "scores.txt
print [ada 120]
print [bob 95]
print [cleo 140]
setwrite []
close "scores.txt
```

Reading is the same the other way round: `openread` opens the file,
`setread` makes `readlist` and `readword` read from it instead of the
keyboard, and `eofp` (end of file) is true when everything has been
read:

```logo
openread "scores.txt
setread "scores.txt
show readlist
show readlist
show readlist
print eofp
setread []
close "scores.txt
```

```text
[ada 120]
[bob 95]
[cleo 140]
true
```

`filep` says whether a file exists, and `erasefile` deletes one: it
complains if the file isn't there, unless you add `"quiet`, as in
`(erasefile "scores "quiet)`. `dir` lists the files on the card.

## A high-score table

Putting it together: a table of high scores that's kept on the card.
`load.scores` reads every line of the file into a list, and
`save.scores` writes the list back out:

```logo
to read.all
if eofp [output []]
output fput readlist read.all
end

to load.scores
if not filep "hiscores.txt [make "hiscores [] stop]
openread "hiscores.txt
setread "hiscores.txt
make "hiscores read.all
setread []
close "hiscores.txt
end

to save.scores
openwrite "hiscores.txt
setwrite "hiscores.txt
foreach :hiscores [print ?]
setwrite []
close "hiscores.txt
end

to add.score :name :points
make "hiscores lput list :name :points :hiscores
save.scores
end

to show.scores
foreach :hiscores [print ?]
end
```

```logo
load.scores
add.score "ada 120
add.score "bob 95
load.scores
show.scores
```

```text
ada 120
bob 95
```

`foreach` runs its instructions once for each item of a list, with `?`
standing for the item. Part 4 says more about it.

The second `load.scores` reads the table back from the file, to show
the scores really were saved. Next time you start Logo, `load.scores`
brings them back.

## Things to try

- Make an array of 7 numbers, one for each day of the week, and add 1 to
  a day's number each time something happens.
- Add `born` years to the phone book people, and write `age :name`.
- Change `show.scores` to print the scores in order, highest first.
  (Hint: `sort` sorts a list of numbers; part 4 shows more.)
- Keep a diary: each time you run `diary`, it asks for a line and adds
  it to a file. (`openappend` opens a file to add to its end.)
- Save your shopping list from chapter 14 to a file, and load it back.
