# 16. Recursion with words and lists

In chapter 10, procedures drew patterns by using themselves on a
smaller size. The same idea works on words and lists, using smaller and
smaller pieces of them. It's how most procedures that work on lists are
built.

## The pattern

Almost every procedure in this chapter has the same shape:

1. **If the word or list is empty, give the answer for "nothing".**
2. **Otherwise, deal with the first item, and use the same procedure on
   the rest** (`butfirst`).

## Counting

How many vowels are in a word? Nothing has no vowels. Otherwise, the
answer is the vowels in the rest of the word, plus one if the first
letter is a vowel:

```logo
to vowelp :letter
output memberp :letter [a e i o u]
end

to count.vowels :w
if emptyp :w [output 0]
ifelse vowelp first :w [output 1 + count.vowels butfirst :w] [output count.vowels butfirst :w]
end
```

```logo
print count.vowels "turtle
print count.vowels "programming
print count.vowels "rhythm
```

```text
2
3
0
```

Follow `count.vowels "cat` through: `c` isn't a vowel, so the answer is
`count.vowels "at`. `a` is, so that's 1 plus `count.vowels "t`, which is
`count.vowels "`, the empty word: 0. So the answer is 1 + 0 = 1.

## Adding up

The same shape adds up a list of numbers:

```logo
to total :numbers
if emptyp :numbers [output 0]
output (first :numbers) + total butfirst :numbers
end
```

```logo
print total [3 1 4 1 5 9]
```

```text
23
```

## Reversing

Reversing builds an answer instead of counting. The reverse of a word
is the reverse of the rest, with the first letter put on the end:

```logo
to reversed :w
if emptyp :w [output "]
output word reversed butfirst :w first :w
end
```

```logo
print reversed "turtle
print reversed "stressed
```

```text
eltrut
desserts
```

Compare this with `backwards` in chapter 13: that one *printed* letters
as it went. This one *outputs* the reversed word, so you can use it in
other procedures. That makes a palindrome checker one line long:

```logo
to palindromep :w
output equalp :w reversed :w
end
```

```logo
print palindromep "racecar
print palindromep "turtle
```

```text
true
false
```

## Keeping some items

This keeps only the items of a list that pass a test, here the numbers
bigger than 10:

```logo
to big.ones :numbers
if emptyp :numbers [output []]
if (first :numbers) > 10 [output fput first :numbers big.ones butfirst :numbers]
output big.ones butfirst :numbers
end
```

```logo
show big.ones [5 12 8 30 11 2]
```

```text
[12 30 11]
```

If the first item passes, it goes on the front (`fput`) of the answer
for the rest; if not, the answer is just the answer for the rest.

## Changing every item

And this changes every item, doubling each number:

```logo
to double.all :numbers
if emptyp :numbers [output []]
output fput 2 * first :numbers double.all butfirst :numbers
end
```

```logo
show double.all [1 2 3 10]
```

```text
[2 4 6 20]
```

Counting, adding, keeping and changing come up so often that part 4
shows Logo's built-in ways of doing them, `filter` and `map`. Writing
them yourself first shows how they work.

## Pig Latin

Pig Latin is a children's secret language: move the first letter of a
word to the end and add "ay", so `logo` becomes `ogolay`. A sentence is
a list of words, so translating one uses the "change every item"
pattern:

```logo
to pig :w
output word butfirst :w word first :w "ay
end

to pig.latin :sentence
if emptyp :sentence [output []]
output fput pig first :sentence pig.latin butfirst :sentence
end
```

```logo
print pig.latin [the turtle can talk]
```

```text
hetay urtletay ancay alktay
```

## Things to try

- Write `count.letter :letter :w`, which counts how many times a letter
  appears in a word.
- Write `biggest :numbers`, which outputs the biggest number in a list.
  (Hint: for a list of one item, the answer is that item.)
- Write `remove.vowels :w`: `remove.vowels "turtle` gives `trtl`.
- Real Pig Latin moves all the consonants before the first vowel:
  `string` becomes `ingstray`. Change `pig` to do that.
- Write `spaced :w`, which puts a space between letters by outputting a
  list: `spaced "logo` gives `[l o g o]`.
