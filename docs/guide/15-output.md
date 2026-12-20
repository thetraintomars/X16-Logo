# 15. Procedures that answer

Some Logo words *do* something: `fd 50` moves the turtle, `print`
prints. Others *work something out* and hand the answer to the word
before them: in `print sum 3 4`, `sum` works out 7 and gives it to
`print`. In `fd random 100`, `random` gives a number to `fd`.

Logo calls the first kind **commands** and the second kind
**operations**. Until now, all your procedures have been commands. This
chapter shows how to write operations.

## OUTPUT

`output` (`op` for short) is how a procedure hands back an answer:

```logo
to double :n
output :n * 2
end
```

```logo
print double 21
print double double 5
fd double 30
```

```text
42
20
```

`double double 5` works from right to left: the inner `double` gives 10,
and the outer one doubles that. `fd double 30` moves the turtle 60.

`output` also ends the procedure: anything after it doesn't run.

## Using the answer

An answer must be used by something. If nothing takes it, Logo
complains:

```logo norun
double 3
```

```text
You don't say what to do with 6
```

That's a hint that you meant `print double 3`, or something else that
uses the 6.

## Some useful operations

```logo
to average :a :b
output (:a + :b) / 2
end

to square.area :side
output :side * :side
end

to circle.area :radius
output 3.14159 * :radius * :radius
end
```

```logo
print average 10 20
print square.area 7
print circle.area 10
```

```text
15
49
314.159
```

Operations that give back words and lists work the same way. This is
the plural maker from chapter 13 as an operation, so its answer can be
used inside a sentence:

```logo
to plural :thing
output word :thing "s
end
```

```logo
print (sentence [I have three] plural "cat [and two] plural "dog)
```

```text
I have three cats and two dogs
```

## Yes-or-no questions

An operation that answers `true` or `false` is called a **predicate**.
Logo has many: `emptyp`, `memberp`, `numberp`, `wordp`, `listp`. By
custom their names end in `p`, for "predicate" (some also have a `?`
name, like `empty?`).

You can write your own:

```logo
to vowelp :letter
output memberp :letter [a e i o u]
end

to evenp :n
output 0 = remainder :n 2
end
```

```logo
print vowelp "e
print vowelp "z
print evenp 10
print evenp 7
```

```text
true
false
true
false
```

Predicates are made for `if`:

```logo
if evenp 10 [print [ten is even]]
```

```text
ten is even
```

## Deciding inside an operation

Now the plural maker can check the word first. Words ending in `s`, `x`
or `ch` add `es`:

```logo
to plural :thing
if memberp last :thing [s x] [output word :thing "es]
if equalp "ch word last butlast :thing last :thing [output word :thing "es]
output word :thing "s
end
```

```logo
print plural "cat
print plural "box
print plural "bus
print plural "church
```

```text
cats
boxes
buses
churches
```

The first `output` that runs gives the answer and ends the procedure,
so a word ending in `x` never gets as far as the last line.

`equalp` is true when two things are the same; `=` does the same job
between numbers or words.

## Things to try

- Write `triple :n` and `half :n`.
- Write `fahrenheit :c`, which turns a Celsius temperature into
  Fahrenheit: multiply by 9, divide by 5, add 32.
- Write `bigger :a :b`, which outputs whichever is bigger. (Hint:
  `ifelse :a > :b [output :a] [output :b]`.)
- Write `lettersp :w`, which is true if a word has more than 5 letters.
- Make `plural` handle `mouse` and `child` as special cases.
