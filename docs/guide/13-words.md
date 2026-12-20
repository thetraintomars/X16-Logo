# 13. Words

A **word** in Logo is any group of letters, digits or other characters
without spaces: `turtle`, `Ada`, `x16`, `42`. Logo can take words apart
and put them together.

## Taking words apart

```logo
print first "Logo
print last "Logo
print butfirst "Logo
print butlast "Logo
```

```text
L
o
ogo
Log
```

`first` is the first character and `last` the last. `butfirst` (`bf`)
is everything except the first, and `butlast` (`bl`) everything except
the last.

`count` says how many characters there are, and `item` picks one by its
place:

```logo
print count "turtle
print item 3 "turtle
```

```text
6
r
```

## Putting words together

`word` joins words into one:

```logo
print word "turtle "s
print word "x 16
print (word "a "b "c "d)
```

```text
turtles
x16
abcd
```

## Capitals

```logo
print uppercase "shout
print lowercase "QUIET
```

```text
SHOUT
quiet
```

## Numbers are words

A number is a word made of digits, so the same commands work on it:

```logo
print first 1984
print count 65536
print word 3 4
print (word 3 4) + 1
```

```text
1
5
34
35
```

`word 3 4` is the word `34`, which is also the number thirty-four.

## Making new words from old

With these pieces you can write procedures that change words. This one
makes a plural the simple way, by adding an s:

```logo
to plural :thing
print word :thing "s
end
```

```logo
plural "cat
plural "turtle
```

```text
cats
turtles
```

It gets `mouse` wrong, of course. Chapter 15 shows how a procedure can
check the word first and decide what to do.

Initials take the first letter of each name:

```logo
to initials :first.name :family.name
print (word first :first.name ". first :family.name ".)
end
```

```logo
initials "Grace "Hopper
```

```text
G.H.
```

## A secret code

Here's a code where each word is written backwards. `backwards` takes
the last character, then does the same to everything before it, and
stops when the word is empty. It's recursion, from chapter 10, on a
word instead of a picture:

```logo
to backwards :w
if emptyp :w [stop]
type last :w
backwards butlast :w
end
```

```logo
backwards "turtle
print "
```

```text
eltrut
```

`type` is like `print` but doesn't start a new line afterwards, so the
letters come out next to each other. `emptyp` is true for the empty
word, which has no characters at all. `print "` prints the empty word,
which just ends the line.

## Things to try

- Print the first and last letters of your name.
- Write `shout :w`, which prints the word in capitals with an `!` on
  the end.
- Write `middle :w`, which prints the word without its first and last
  letters.
- Use `backwards` on `racecar` and `level`. Words that are the same
  backwards are called palindromes. Find some more.
- Write `spell :w`, which prints each letter of a word on its own line.
