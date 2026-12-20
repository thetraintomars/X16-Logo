# 14. Lists

A **list** is a group of things in square brackets: `[apples bananas
cherries]`, `[3 1 4 1 5]`, or a whole sentence, `[the turtle is
green]`. The things in a list can be words, numbers or other lists.

You've been using lists since chapter 1: `print [Hello!]` prints a list,
and `repeat 4 [fd 60 rt 90]` takes a list of instructions.

## Taking lists apart

The commands that take words apart work on lists too, but they work on
the items instead of the characters:

```logo
make "fruit [apples bananas cherries]
print first :fruit
print last :fruit
print butfirst :fruit
print count :fruit
print item 2 :fruit
```

```text
apples
cherries
bananas cherries
3
bananas
```

## Building lists

There are several ways to make a list, and they differ in how they
treat their inputs. `show` prints lists with their brackets, so you can
see the difference:

```logo
show sentence [a b] [c d]
show list [a b] [c d]
show fput "x [a b c]
show lput "x [a b c]
```

```text
[a b c d]
[[a b] [c d]]
[x a b c]
[a b c x]
```

- `sentence` (`se`) takes the items out of its inputs and makes one
  flat list.
- `list` keeps each input whole, so lists end up inside the list.
- `fput` puts a thing at the front of a list; `lput` puts it last.

## Lists inside lists

A list inside a list counts as one item:

```logo
make "shapes [[square 4] [triangle 3] [hexagon 6]]
print count :shapes
show first :shapes
print last first :shapes
```

```text
3
[square 4]
4
```

`last first :shapes` is read from right to left: the first item is
`[square 4]`, and its last item is `4`.

## Is it in the list?

`memberp` is true if a thing is in a list:

```logo
print memberp "bananas :fruit
print memberp "grapes :fruit
```

```text
true
false
```

## A shopping list

Here's a shopping list that grows. `buy` adds a thing to the end of it,
and `check.list` prints it with a count:

```logo
to buy :thing
make "shopping lput :thing :shopping
end

to check.list
print (sentence [I need] count :shopping [things:])
print :shopping
end
```

```logo
make "shopping []
buy "milk
buy "bread
buy "eggs
check.list
```

```text
I need 3 things:
milk bread eggs
```

`[]` is the **empty list**, with nothing in it.

## A random sentence maker

`pick` (from chapter 9) picks an item from a list at random. Picking
words from lists of nouns, verbs and so on makes sentences, some of
them silly:

```logo
to silly.sentence
print (sentence pick [the a] pick [turtle robot teacher dog]
        pick [eats paints chases sings] pick [the a]
        pick [banana song moon computer])
end
```

```logo
repeat 3 [silly.sentence]
```

A list in parentheses can go on over several lines, as long as the
brackets are closed at the end. This is how programs that make up
stories, poems or names begin.

## Lists of instructions

A list of instructions is a list like any other, which is why `repeat`
can take one. `run` runs a list of instructions:

```logo
make "drawing [repeat 5 [fd 60 rt 144]]
cs
run :drawing
```

A program can build instructions as a list and run them: chapter 18
uses that.

## Things to try

- Make a list of your favourite foods and print the second one.
- Write `last.two :list`, which prints only the last two items of a
  list. (Hint: if `count :list` is more than 2, use `last.two` on its
  `butfirst`.)
- Add a `remove.first` procedure to the shopping list that takes off
  the first thing (`butfirst`).
- Make the silly sentence maker longer: add adjectives like `green` and
  `enormous` before the nouns.
- Make a list of shapes like `[[square 4] [pentagon 5]]` and use
  `poly` from chapter 5 to draw each one.
