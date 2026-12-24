# 4. Arrays and property lists

Arrays hold a fixed number of members that can be changed in place.
Property lists keep named values attached to a word.

## Arrays

### {}
`{a b c}` · `{a b c}@0`
Typed in braces, an array. `@0` makes it count from 0 instead of 1.

```logo
make "a {10 20 30}
print item 2 :a
```
```text
20
```

### ARRAY
`ARRAY size` · `(ARRAY size origin)`
A new array of that many empty members, counting from 1, or from the
origin.

```logo
make "a array 3
setitem 1 :a "x
show :a
```
```text
{x [] []}
```

### SETITEM
`SETITEM n array value`
Changes member n of the array. Every name sharing the array sees the
change.

```logo
make "a {1 2 3}
setitem 2 :a 99
show :a
```
```text
{1 99 3}
```

### .SETITEM
`.SETITEM n array value`
SETITEM without the check that stops an array being put inside
itself. For experts.

### MDARRAY
`MDARRAY [sizes]` · `(MDARRAY [sizes] origin)`
An array of arrays: `mdarray [2 3]` is 2 rows of 3.

```logo
make "m mdarray [2 3]
mdsetitem [2 3] :m 7
show :m
```
```text
{{[] [] []} {[] [] 7}}
```

### MDITEM
`MDITEM [indexes] array`
A member of an array of arrays.

```logo
make "m {{1 2} {3 4}}
print mditem [2 1] :m
```
```text
3
```

### MDSETITEM
`MDSETITEM [indexes] array value`
Changes a member of an array of arrays. See MDARRAY.

### LISTTOARRAY
`LISTTOARRAY list` · `(LISTTOARRAY list origin)`
An array with the list's members.

```logo
show listtoarray [a b c]
```
```text
{a b c}
```

### ARRAYTOLIST
`ARRAYTOLIST array`
A list with the array's members. Copying both ways gives a separate
array: `listtoarray arraytolist :a`.

```logo
show arraytolist {x y}
```
```text
[x y]
```

### ARRAYP, ARRAY?
`ARRAYP thing`
TRUE if the thing is an array.

```logo
print arrayp {1 2}
print arrayp [1 2]
```
```text
true
false
```

## Changing in place

### .SETFIRST, .SETBF
`.SETFIRST list value` · `.SETBF list rest`
Change a list itself instead of making a new one. Every name sharing
the list sees it, and a list typed inside a procedure changes the
procedure. For experts.

### .EQ
`.EQ a b`
TRUE if a and b are the very same list or array, not just equal.

```logo
make "a {1}
make "b :a
print .eq :a :b
print .eq :a {1}
```
```text
true
false
```

## Property lists

### PPROP
`PPROP name property value`
Gives the word a property with that value.

```logo
pprop "dog "legs 4
print gprop "dog "legs
```
```text
4
```

### GPROP
`GPROP name property`
The property's value, or the empty list if it has none.

```logo
show gprop "cat "wings
```
```text
[]
```

### REMPROP
`REMPROP name property`
Takes the property away.

```logo
pprop "dog "legs 4
remprop "dog "legs
show gprop "dog "legs
```
```text
[]
```

### PLIST
`PLIST name`
All the word's properties and values, as a list.

```logo
pprop "dog "legs 4
pprop "dog "sound "woof
show plist "dog
```
```text
[sound woof legs 4]
```

### PLISTP, PLIST?
`PLISTP name`
TRUE if the word has any properties.

```logo
pprop "dog "legs 4
print plistp "dog
```
```text
true
```

### PLISTS
`PLISTS`
A contents list of every property list, for PO or SAVEL:
`[[] [] [names]]`.

```logo
pprop "dog "legs 4
show plists
```
```text
[[] [] [dog]]
```
