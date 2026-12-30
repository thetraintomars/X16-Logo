# 5. Memory

An address is a cell. *Data space* is where variables, CREATEd tables
and ALLOT go: 24 KB of banked memory from $A000, which X16 Forth maps
in as each `@` or `!` needs it. Addresses below $A000 are ordinary RAM.
A cell is 2 bytes, low byte first; a character is 1 byte.

## Fetching and storing

### `@` `!`
`@ ( addr -- x )` · `! ( x addr -- )`
Fetch the cell at an address; store one there.

```forth
variable v  42 v !  v @ .
```
```text
42
```

### `C@` `C!`
`C@ ( addr -- c )` · `C! ( c addr -- )`
The same for one byte.

```forth
create b 2 allot  65 b c!  b c@ emit
```
```text
A
```

### `+!`
`+! ( n addr -- )`
Adds n to the cell at addr.

```forth
variable count  0 count !  5 count +!  5 count +!  count @ .
```
```text
10
```

### `2@` `2!`
`2@ ( addr -- x1 x2 )` · `2! ( x1 x2 addr -- )`
A pair of cells, or a double number: x2 at addr, x1 in the cell after.

```forth
create pair 2 cells allot  1 2 pair 2!  pair 2@ .s
```
```text
<2> 1 2
```

### `?`
`? ( addr -- )`
Prints the cell at addr: `@ .`.

```forth
variable n  7 n !  n ?
```
```text
7
```

## Variables, constants, values

### `VARIABLE`
`VARIABLE name ( -- )`
Makes a variable: name gives the address of a cell of its own.

```forth
variable score  100 score !  score @ .
```
```text
100
```

### `CONSTANT`
`CONSTANT name ( x -- )`
Makes a word that gives x.

```forth
365 constant days  days 2 * .
```
```text
730
```

### `VALUE` `TO`
`VALUE name ( x -- )` · `TO name ( x -- )`
A value gives its number as a constant does, and `TO` changes it.

```forth
10 value lives  lives .  9 to lives  lives .
```
```text
10 9
```

### `BUFFER:`
`BUFFER: name ( u -- )`
Makes u bytes of data space with a name that gives their address (not
cleared).

```forth
80 buffer: line  line 80 erase  line c@ .
```
```text
0
```

## Making room

### `HERE`
`HERE ( -- addr )`
The next free address in data space (or in the fast area, after FAST).

### `ALLOT`
`ALLOT ( n -- )`
Takes n bytes at HERE (a negative n gives them back).

### `,` `C,`
`, ( x -- )` · `C, ( c -- )`
Stores a cell, or a byte, at HERE and moves HERE on: how tables are
filled as they are made.

```forth
create primes 2 , 3 , 5 , 7 ,
primes 3 cells + @ .
```
```text
7
```

### `CREATE`
`CREATE name ( -- )`
Names the address HERE has: with ALLOT or `,` after it, a table or
array. With DOES> (group 8), a defining word.

```forth
create squares 0 c, 1 c, 4 c, 9 c, 16 c,
squares 4 + c@ .
```
```text
16
```

### `UNUSED`
`UNUSED ( -- u )`
How many bytes are left where HERE is.

```forth
unused 20000 > .
```
```text
-1
```

### `PAD`
`PAD ( -- addr )`
A scratch area at the top of data space, for a program's own use
(Forth's words don't touch it).

### `FAST` `BANKED`
`FAST ( -- )` · `BANKED ( -- )`
X16 Forth's two places for data: after FAST, HERE, ALLOT, `,`,
VARIABLE, CREATE and the rest use the fast area, 8 KB of ordinary RAM
that compiled code reaches in a single instruction; BANKED goes back
to data space. Each keeps its own HERE; MARKER puts both back.

```forth
fast variable hits banked
0 hits !  1 hits +!  hits ?
```
```text
1
```

In Logo with Forth there is no fast area: after FAST, anything that
takes room is "Data space full" until BANKED.

## Cells and characters

### `CELLS` `CELL+`
`CELLS ( n -- n*2 )` · `CELL+ ( addr -- addr+2 )`
The size of n cells; the next cell's address.

```forth
10 cells .  100 cell+ .
```
```text
20 102
```

### `CHARS` `CHAR+`
`CHARS ( n -- n )` · `CHAR+ ( addr -- addr+1 )`
The same for characters (a byte each).

```forth
10 chars .  100 char+ .
```
```text
10 101
```

### `ALIGN` `ALIGNED`
`ALIGN ( -- )` · `ALIGNED ( addr -- addr )`
For other Forths, where cells must start at an even address; on the
X16 any address will do, so they change nothing.

## Blocks of memory

### `FILL`
`FILL ( addr u c -- )`
Stores c in u bytes from addr.

```forth
create row 5 allot  row 5 char * fill  row 5 type
```
```text
*****
```

### `ERASE`
`ERASE ( addr u -- )`
Stores 0 in u bytes.

### `BLANK`
`BLANK ( addr u -- )`
Stores spaces in u bytes.

### `MOVE`
`MOVE ( from to u -- )`
Copies u bytes; the two places may overlap.

```forth
s" Forth" pad swap move  pad 5 type
```
```text
Forth
```

### `CMOVE` `CMOVE>`
`CMOVE ( from to u -- )` · `CMOVE> ( from to u -- )`
Copy a byte at a time, from the first byte up, or from the last down:
what to use when the overlap matters.

### `DUMP`
`DUMP ( addr u -- )`
Shows u bytes from addr in hex, 8 a line, with the address first.

```forth
create d 3 c, 65 c, 255 c,
hex d 3 dump decimal
```

## Structures

A structure gives names to the places inside a record, each name
adding its offset to an address.

### `BEGIN-STRUCTURE` `END-STRUCTURE`
`BEGIN-STRUCTURE name ( -- addr 0 )` · `END-STRUCTURE ( addr n -- )`
Start and end a structure; name then gives its size in bytes.

### `FIELD:` `CFIELD:` `+FIELD`
`FIELD: name ( n1 -- n2 )` · `CFIELD: name ( n1 -- n2 )` · `+FIELD name ( n1 size -- n2 )`
A field a cell big, a byte big, or size bytes big; name adds the
field's offset to an address.

```forth
begin-structure point
  field: p.x
  field: p.y
end-structure
create here-pt point allot
3 here-pt p.x !  4 here-pt p.y !
here-pt p.y @ .  point .
```
```text
4 4
```
