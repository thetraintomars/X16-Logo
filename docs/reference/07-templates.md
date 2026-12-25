# 7. Templates and higher-order

A template is instructions with gaps, run once for each value. In
`[? * 2]`, `?` is the value; with several, `?1` `?2`. `[[x] :x * 2]`
names it instead, and a procedure's name works too. In FOREACH and
the others, `#` is the position and `?REST` what is left. A list with
no gaps, or a procedure with no inputs, needs no template: RUN runs
it (chapter 6), as in `foreach [hello goodbye] [run ?]`.

## Running a template

### APPLY
`APPLY template [inputs]`
Runs the template with the members of the list as its inputs.

```logo
print apply "sum [3 4]
print apply [? * 2] [5]
```
```text
7
10
```

### INVOKE
`INVOKE template input` · `(INVOKE template in1 in2 ...)`
Runs the template with these inputs: one at least. For none, use
`APPLY template []` or RUN.

```logo
print invoke [? * 3] 5
print (invoke [?1 + ?2] 3 4)
```
```text
15
7
```

## Every member

### FOREACH
`FOREACH data [template]` · `(FOREACH data1 data2 ... [template])`
Runs the template for each member of a list, word or array.

```logo
foreach [red green] [print se # ?]
(foreach [a b] [1 2] [pr word ?1 ?2])
```
```text
1 red
2 green
a1
b2
```

On an array, `#` is the index SETITEM takes:

```logo
make "p {10 20}
foreach :p [setitem # :p ? * 2]
show :p
```
```text
{20 40}
```

### MAP
`MAP template data` · `(MAP template data1 data2 ...)`
A list of what the template outputs for each member.

```logo
show map [? * 2] [1 2 3]
show map [[x] :x * :x] [1 2 3]
show (map [?1 + ?2] [1 2] [10 20])
```
```text
[2 4 6]
[1 4 9]
[11 22]
```

### MAP.SE
`MAP.SE template data`
Like MAP, but the outputs are joined as by SENTENCE.

```logo
show map.se [list ? ?] [a b]
```
```text
[a a b b]
```

### FILTER
`FILTER template data`
The members for which the template outputs TRUE.

```logo
show filter [? > 2] [1 5 2 7]
```
```text
[5 7]
```

### FIND
`FIND template data`
The first member for which the template outputs TRUE, or `[]`.

```logo
print find [? > 2] [1 5 2 7]
```
```text
5
```

### REDUCE
`REDUCE template data`
Combines all the members with a template of two inputs. It starts
at the end of the list and works back to the front.

```logo
print reduce "sum [1 2 3 4]
print reduce [?1 - ?2] [10 3 2]
```
```text
10
9
```

### CASCADE
`CASCADE count template start` · `CASCADE [test] template start`
Starts with a value and runs the template on it again and again:
that many times, or until the test is TRUE. `#` counts the rounds.

```logo
print cascade 5 [? * 2] 1
print cascade [? > 100] [? * 2] 1
show cascade 3 [lput # ?] []
```
```text
32
128
[1 2 3]
```

`(CASCADE count t1 start1 t2 start2 ...)` keeps several values: `?1`
`?2` in each template. This makes Fibonacci numbers:

```logo
print (cascade 5 [?1 + ?2] 1 [?1] 0)
```
```text
8
```

## Library templates

These load from the library the first time they are used.

### CROSSMAP
`CROSSMAP template [list1 list2]`
Runs the template on every way of taking one member from each
list.

```logo
show crossmap "word [[a b] [1 2]]
```
```text
[a1 a2 b1 b2]
```

### CASCADE.2
`CASCADE.2 count t1 start1 t2 start2`
CASCADE with two values, as UCBLogo has it.

### TRANSFER
`TRANSFER [test] template inbasket`
Moves members one at a time from `?in` to `?out` with the template,
until the test is TRUE or none are left.

```logo
show transfer [] [fput ?in ?out] [a b]
```
```text
[b a]
```
