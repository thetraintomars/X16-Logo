# 6. Far memory

X16 Forth's own: every bank of memory it isn't using itself, about
1.8 MB on a 2 MB X16 and 200 KB on 512 KB. A *far address* is a double
number (group 4), so `M+` and `D+` step through it. A far address with
a high cell of 0 is an ordinary one (data space, the fast area, RAM
below $A000), so these words copy between them and far memory too.
MARKER gives far memory back.

### `FAR-BUFFER:`
`FAR-BUFFER: name ( u -- )`
Takes u bytes of far memory (not cleared); name gives the far address
of the first. More than is left is an error.

```forth
1000 far-buffer: scores
```

In Logo with Forth there is no far memory: FAR-BUFFER: is "Data space
full".

### `FAR-UNUSED`
`FAR-UNUSED ( -- ud )`
How many bytes of far memory are left, a double.

```forth
far-unused 100000. d< .
```
```text
0
```

In Logo with Forth, always 0: there is no far memory.

### `FAR-C@` `FAR-C!`
`FAR-C@ ( fa -- c )` · `FAR-C! ( c fa -- )`
Fetch and store a byte at a far address.

```forth
1000 far-buffer: bytes
65 bytes far-c!  bytes far-c@ emit
```
```text
A
```

### `FAR@` `FAR!`
`FAR@ ( fa -- x )` · `FAR! ( x fa -- )`
Fetch and store a cell (low byte first, as `@`).

```forth
100 far-buffer: cells-far
1234 cells-far 10 m+ far!  cells-far 10 m+ far@ .
```
```text
1234
```

### `FAR-FILL`
`FAR-FILL ( fa u c -- )`
Stores c in u bytes from fa.

```forth
100 far-buffer: blanks
blanks 100 32 far-fill  blanks 99 m+ far-c@ .
```
```text
32
```

### `FAR-MOVE`
`FAR-MOVE ( fa1 fa2 u -- )`
Copies u bytes from fa1 to fa2; they may overlap. An address in data
space with a 0 added (`addr 0`) is a far address, so this copies in
and out of data space.

```forth
100 far-buffer: words-far
: keep ( addr u -- )  >r 0 words-far r> far-move ;
s" hello" keep
words-far pad 0 5 far-move  pad 5 type
```
```text
hello
```
