# 31. Project: a unit converter

This chapter puts the last two together in one program. It changes
centimetres to inches, kilograms to pounds, Celsius to Fahrenheit and
so on. You type a line such as `10 cm in` and it answers. It's built in
small pieces, and each piece is tried on its own before the next one
uses it. That's how most real programs get written.

## The rules, as data

Each rule says which unit it starts from, which unit it ends with, and
how to get from one to the other. The "how" is a template, like the
ones MAP and FILTER use, with `?` standing for the amount:

```logo
make "rules [
  [cm in [? / 2.54]] [in cm [? * 2.54]]
  [km miles [? / 1.609]] [miles km [? * 1.609]]
  [kg lb [? * 2.205]] [lb kg [? / 2.205]]
  [c f [? * 9 / 5 + 32]] [f c [(? - 32) * 5 / 9]]
]
```

Keeping the rules in a list, not in the procedures, means adding a new
unit later is one more item in the list. None of the procedures has to
change.

## Finding a rule

`find` looks through a list and outputs the first item that passes a
test, or the empty list if none does. Here the test is that the rule's
first word is the "from" unit and its second word is the "to" unit:

```logo
to find.rule :from :to
output find [and (first ?) = :from (item 2 ?) = :to] :rules
end
```

```logo
show find.rule "cm "in
show find.rule "cm "kg
```

```text
[cm in [? / 2.54]]
[]
```

## Doing the sum

`invoke` runs a template with an input, so `invoke [? / 2.54] 10` works
out 10 / 2.54. The answer usually has a long tail of decimals, so
`to.2dp` rounds it to two places:

```logo
to to.2dp :x
output (round :x * 100) / 100
end

to convert :amount :from :to
localmake "rule find.rule :from :to
if emptyp :rule [output []]
output to.2dp invoke last :rule :amount
end
```

```logo
print convert 10 "in "cm
print convert 100 "c "f
print convert 98.6 "f "c
show convert 3 "kg "cm
```

```text
25.4
212
37
[]
```

`convert` outputs the empty list when there's no rule, so whoever uses
it can tell "no answer" apart from a number.

## Checking what was typed

People type all sorts of things. Before doing any sums, `convert.line`
checks the line has three words and that the first is a number, and it
says what's wrong if not. Each check ends with `stop`, so only a good
line gets as far as the last instruction:

```logo
to convert.line :line
if not equalp count :line 3 [print [Please type an amount and two units, like: 10 cm in] stop]
localmake "amount first :line
if not numberp :amount [(print :amount [isn't a number.]) stop]
localmake "answer convert :amount item 2 :line item 3 :line
if emptyp :answer [(print [I can't change] item 2 :line [into] item 3 :line) stop]
(print :amount item 2 :line [=] :answer item 3 :line)
end
```

```logo
convert.line [37 c f]
convert.line [ten cm in]
convert.line [5 kg cm]
convert.line [5 kg]
```

```text
37 c = 98.6 f
ten isn't a number.
I can't change kg into cm
Please type an amount and two units, like: 10 cm in
```

## Listing the units

The rules list doubles as the help text:

```logo
to show.units
foreach :rules [(print first ? [to] item 2 ?)]
end
```

## The menu loop

The last piece reads a line, decides what it is, and goes round again.
`forever` keeps it going; the `stop` in the `quit` clause ends the whole
procedure, as chapter 30 showed. An empty line is skipped, so pressing
Return by mistake does nothing:

```logo
to converter
print [Type an amount and two units (10 cm in),]
print [units to see them all, or quit to stop.]
forever [
  localmake "line readlist
  if not emptyp :line [case first :line [
    [[quit] print [Goodbye!] stop]
    [[units] show.units]
    [else convert.line :line]
  ]]
]
end
```

```logo
converter
```
<!-- input: 10 cm in -->
<!-- input: units -->
<!-- input:  -->
<!-- input: 37 c f -->
<!-- input: quit -->

```text
Type an amount and two units (10 cm in),
units to see them all, or quit to stop.
10 cm in
10 cm = 3.94 in
units
cm to in
in to cm
km to miles
miles to km
kg to lb
lb to kg
c to f
f to c

37 c f
37 c = 98.6 f
quit
Goodbye!
```

## How it fits together

| Procedure | Job | Uses |
|---|---|---|
| `converter` | reads lines and chooses what to do | `show.units`, `convert.line` |
| `convert.line` | checks a line and prints the answer | `convert` |
| `convert` | works out one answer, or `[]` | `find.rule`, `to.2dp` |
| `find.rule` | looks up a rule | the `rules` list |

Each procedure does one job and can be tried at the prompt by itself.
When something goes wrong, you can test the pieces from the bottom up
until you find the one that misbehaves, the way chapter 22 did.

## Things to try

- Add litres and pints (1 litre is about 1.76 pints), both ways round.
- Writing every rule twice is tedious. Write `both :a :b :factor`,
  which adds two rules to the list, one that multiplies and one that
  divides. (Temperatures don't fit this pattern. Why not?)
- Make `units` print each unit only once, not once per rule.
- Let the user type `10 cm` and be asked which unit they want.
