# 7. Control

Choosing and repeating. These work only inside a definition (at the
prompt they say they only work inside one).

## Choosing

### `IF` `ELSE` `THEN`
`IF ( flag -- ) ... THEN` · `IF ( flag -- ) ... ELSE ... THEN`
Runs the words after IF if the flag isn't 0, else the words after
ELSE, if there is one. THEN ends it.

```forth
: sign. ( n -- )
  0< if ." negative" else ." not negative" then cr ;
-3 sign.  4 sign.
```
```text
negative
not negative
```

### `CASE` `OF` `ENDOF` `ENDCASE`
`CASE ( x -- ) ... n OF ... ENDOF ... ENDCASE`
Compares x with each OF's number in turn and runs the words up to that
ENDOF on the first that is equal. Words before ENDCASE run if none
was, with x on the stack; ENDCASE drops x.

```forth
: day ( n -- )
  case
    1 of ." Monday" endof
    2 of ." Tuesday" endof
    ." another day"
  endcase cr ;
2 day  9 day
```
```text
Tuesday
another day
```

## Counted loops

### `DO` `LOOP`
`DO ( limit start -- ) ... LOOP`
Runs the words between start and limit-1 times, counting up by one.
At least once, even when start is already limit or more (use ?DO).

```forth
: count5 ( -- )  5 0 do i . loop cr ;
count5
```
```text
0 1 2 3 4
```

### `?DO`
`?DO ( limit start -- ) ... LOOP`
DO, but not at all when start equals limit.

```forth
: stars ( n -- )  0 ?do [char] * emit loop cr ;
3 stars  0 stars
```
```text
***
```

### `+LOOP`
`DO ... ( n -- ) +LOOP`
Ends a DO loop counting by n, up or down: it stops when the count
crosses the line between limit-1 and limit.

```forth
: evens ( -- )  10 0 do i . 2 +loop cr ;
: down ( -- )  0 10 do i . -3 +loop cr ;
evens down
```
```text
0 2 4 6 8
10 7 4 1
```

### `I` `J`
`I ( -- n )` · `J ( -- n )`
The innermost loop's count; the next loop out's.

```forth
: table ( -- )  3 1 do  4 1 do i j * . loop cr  loop ;
table
```
```text
1 2 3
2 4 6
```

### `LEAVE`
`LEAVE ( -- )`
Ends the loop now, going on after LOOP.

```forth
: first-big ( -- )
  100 0 do  i i * 50 > if i . leave then  loop cr ;
first-big
```
```text
8
```

### `UNLOOP`
`UNLOOP ( -- )`
Forgets a loop's counters, so EXIT can leave the word from inside it
(once for each loop to leave).

```forth
: find7 ( -- )
  10 0 do  i 7 = if ." found" cr unloop exit then  loop
  ." no" cr ;
find7
```
```text
found
```

## Other loops

### `BEGIN` `UNTIL`
`BEGIN ... ( flag -- ) UNTIL`
Runs the words, again and again, until the flag is true.

```forth
: halve ( n -- )  begin dup . 2/ dup 0= until drop cr ;
40 halve
```
```text
40 20 10 5 2 1
```

### `WHILE` `REPEAT`
`BEGIN ... ( flag -- ) WHILE ... REPEAT`
Tests at WHILE: if true, runs the rest and goes round again; if false,
goes on after REPEAT.

```forth
: digits ( n -- count )
  0 swap  begin dup while  10 /  swap 1+ swap  repeat drop ;
12345 digits .
```
```text
5
```

### `AGAIN`
`BEGIN ... AGAIN`
For ever, until EXIT, an error or the STOP key (Ctrl+C).

```forth norun
: forever ( -- )  begin ." again " again ;
```

## Leaving a word

### `EXIT`
`EXIT ( -- )`
Leaves the word now (inside a DO loop, UNLOOP first).

```forth
: check ( n -- )
  dup 0< if drop ." negative" cr exit then  . cr ;
-1 check  5 check
```
```text
negative
5
```

### `RECURSE`
`RECURSE ( -- )`
Calls the word being defined (its name isn't found until `;`). A call
that is a word's last action is a jump, so it doesn't fill the return
stack.

```forth
: fact ( n -- n! )  dup 1 > if dup 1- recurse * then ;
6 fact .
```
```text
720
```
