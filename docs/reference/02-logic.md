# 2. Comparing and logic

Tests that output TRUE or FALSE, and the words that combine them.
Letters compare without regard to case unless
`make "caseignoredp "false`.

## Comparing

### =, EQUALP, EQUAL?
`a = b` · `EQUALP a b`
TRUE if a and b are the same: numbers by value, words by their
letters, lists member by member.

```logo
print 3 = 3.0
print "Cat = "cat
print [1 [2]] = [1 [2]]
```
```text
true
true
true
```

### <>, NOTEQUALP, NOTEQUAL?
`a <> b` · `NOTEQUALP a b`
TRUE if a and b are not the same.

```logo
print 3 <> 4
```
```text
true
```

### <, LESSP, LESS?
`a < b` · `LESSP a b`
TRUE if the number a is less than b.

```logo
print 2 < 5
```
```text
true
```

### >, GREATERP, GREATER?
`a > b` · `GREATERP a b`
TRUE if the number a is more than b.

```logo
print 2 > 5
```
```text
false
```

### <=, LESSEQUALP, LESSEQUAL?
`a <= b` · `LESSEQUALP a b`
TRUE if a is less than or equal to b.

```logo
print 5 <= 5
```
```text
true
```

### >=, GREATEREQUALP, GREATEREQUAL?
`a >= b` · `GREATEREQUALP a b`
TRUE if a is more than or equal to b.

```logo
print 4 >= 5
```
```text
false
```

### BEFOREP, BEFORE?
`BEFOREP word1 word2`
TRUE if word1 comes before word2 in alphabetical order.

```logo
print beforep "apple "banana
```
```text
true
```

## What kind of thing

### NUMBERP, NUMBER?
`NUMBERP thing`
TRUE if the thing is a number.

```logo
print numberp 42
print numberp "forty
```
```text
true
false
```

### WORDP, WORD?
`WORDP thing`
TRUE if the thing is a word. Numbers are words too.

```logo
print wordp "hello
print wordp [hello]
```
```text
true
false
```

### LISTP, LIST?
`LISTP thing`
TRUE if the thing is a list.

```logo
print listp [a b]
```
```text
true
```

### EMPTYP, EMPTY?
`EMPTYP thing`
TRUE for the empty word `"` or the empty list `[]`.

```logo
print emptyp []
print emptyp bf [a]
```
```text
true
true
```

## Combining

### AND
`AND tf1 tf2` · `(AND tf1 tf2 tf3 ...)`
TRUE if every input is TRUE. An input can be a list of instructions,
run only when it is needed.

```logo
make "x 0
print and [:x > 0] [10 / :x > 2]
```
```text
false
```

### OR
`OR tf1 tf2` · `(OR tf1 tf2 tf3 ...)`
TRUE if any input is TRUE.

```logo
print or 1 > 2 3 > 2
```
```text
true
```

### NOT
`NOT tf`
TRUE for FALSE, and FALSE for TRUE.

```logo
print not emptyp [a]
```
```text
true
```
