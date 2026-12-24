# 3. Words and lists

Taking words and lists apart and putting them together. None of these
change the word or list they are given: they output a new one.

## Taking apart

### FIRST
`FIRST thing`
The first member of a list, or the first letter of a word.

```logo
print first [red green blue]
print first "hello
```
```text
red
h
```

### BUTFIRST, BF
`BUTFIRST thing`
Everything but the first member or letter.

```logo
show bf [red green blue]
print bf "hello
```
```text
[green blue]
ello
```

### LAST
`LAST thing`
The last member or letter.

```logo
print last [red green blue]
```
```text
blue
```

### BUTLAST, BL
`BUTLAST thing`
Everything but the last member or letter.

```logo
show bl [red green blue]
```
```text
[red green]
```

### ITEM
`ITEM n thing`
Member or letter number n, counting from 1. Works on arrays too.

```logo
print item 2 [red green blue]
print item 3 "hello
```
```text
green
l
```

### COUNT
`COUNT thing`
How many members or letters.

```logo
print count [red green blue]
print count "hello
```
```text
3
5
```

### FIRSTS
`FIRSTS list`
The first member of each list in a list.

```logo
show firsts [[a b] [c d] [e f]]
```
```text
[a c e]
```

### BUTFIRSTS, BFS
`BUTFIRSTS list`
Each list in a list without its first member.

```logo
show bfs [[a b] [c d]]
```
```text
[[b] [d]]
```

## Putting together

### FPUT
`FPUT thing list`
The list with the thing put in front.

```logo
show fput "a [b c]
```
```text
[a b c]
```

### LPUT
`LPUT thing list`
The list with the thing put on the end.

```logo
show lput "d [b c]
```
```text
[b c d]
```

### LIST
`LIST a b` · `(LIST a b c ...)`
A list of its inputs, each one a member.

```logo
show list [a b] "c
show (list 1 2 3)
```
```text
[[a b] c]
[1 2 3]
```

### SENTENCE, SE
`SENTENCE a b` · `(SENTENCE a b c ...)`
A list of its inputs, with lists opened up one level.

```logo
show se [a b] "c
show (se [a] [b c] "d)
```
```text
[a b c]
[a b c d]
```

### WORD
`WORD a b` · `(WORD a b c ...)`
The words joined into one.

```logo
print word "snow "ball
print (word "x 1 "y)
```
```text
snowball
x1y
```

### REVERSE
`REVERSE thing`
The list or word back to front.

```logo
show reverse [1 2 3]
print reverse "stop
```
```text
[3 2 1]
pots
```

## Searching

### MEMBERP, MEMBER?
`MEMBERP thing data`
TRUE if the thing is a member of the list, or a letter of the word.

```logo
print memberp "c [a b c]
print memberp "z "hello
```
```text
true
false
```

### MEMBER
`MEMBER thing data`
The list from where the thing is found, or the empty list.

```logo
show member "c [a b c d]
```
```text
[c d]
```

### SUBSTRINGP, SUBSTRING?
`SUBSTRINGP word1 word2`
TRUE if word1 is found inside word2.

```logo
print substringp "now "snowman
```
```text
true
```

### SORT
`SORT list` · `(SORT list [test])`
The list in order: numbers, then words, then lists. The test says
whether its first input goes first.

```logo
show sort [pear 3 apple 1]
show (sort [1 5 3] [[a b] :a > :b])
```
```text
[1 3 apple pear]
[5 3 1]
```

## Letters

### ASCII
`ASCII char`
The character's code.

```logo
print ascii "A
```
```text
65
```

### RAWASCII
`RAWASCII char`
The same as ASCII here, kept so UCBLogo programs run.

```logo
print rawascii "a
```
```text
97
```

### CHAR
`CHAR code`
The character with that code.

```logo
print char 65
```
```text
A
```

### UPPERCASE, LOWERCASE
`UPPERCASE word` · `LOWERCASE word`
The word in capitals, or in small letters.

```logo
print uppercase "hello
print lowercase "HELLO
```
```text
HELLO
hello
```

### VBARREDP, VBARRED?, BACKSLASHEDP, BACKSLASHED?
`VBARREDP char`
Kept so UCBLogo programs run. This Logo doesn't remember which
characters were barred, so it always outputs FALSE.

```logo
print vbarredp "a
```
```text
false
```

## Making words

### GENSYM
`GENSYM`
A new word each time: G1, G2 and so on.

```logo
print gensym
```

### QUOTED
`QUOTED thing`
A word with `"` in front; a list as it is.

```logo
print quoted "abc
```
```text
"abc
```

### PARSE
`PARSE word`
The list READLIST would give for that text.

```logo
show parse "|fd 10 [rt 90]|
```
```text
[fd 10 [rt 90]]
```

### RUNPARSE
`RUNPARSE thing`
The list split at operators, as Logo does before running it.

```logo
show runparse "|print 3+4|
```
```text
[print 3 + 4]
```

## Library lists

These load from the library the first time they are used.

### PICK
`PICK data`
A member chosen at random.

```logo
print pick [red green blue]
```

### REMOVE
`REMOVE thing data`
The data without that thing.

```logo
show remove "a [a b a c]
```
```text
[b c]
```

### REMDUP
`REMDUP data`
The data with repeats taken out, keeping the last of each.

```logo
show remdup [a b a c]
```
```text
[b a c]
```

### COMBINE
`COMBINE thing1 thing2`
WORD if thing2 is a word, FPUT if it is a list.

```logo
show combine "a [b c]
show combine "a "b
```
```text
[a b c]
ab
```

### CSEQ
`CSEQ from to`
A list of the letters from one to the other.

```logo
show cseq "a "e
```
```text
[a b c d e]
```

### PUSH, POP
`PUSH "stack thing` · `POP "stack`
Use a variable as a stack: PUSH puts a thing on top, POP takes the
top one off and outputs it. Give the variable's name, with `"`.

```logo
make "s []
push "s 1
push "s 2
print pop "s
show :s
```
```text
2
[1]
```

### QUEUE, DEQUEUE
`QUEUE "queue thing` · `DEQUEUE "queue`
Use a variable as a queue: QUEUE adds a thing at the end, DEQUEUE
takes the first one off and outputs it.

```logo
make "q []
queue "q 1
queue "q 2
print dequeue "q
show :q
```
```text
1
[2]
```
