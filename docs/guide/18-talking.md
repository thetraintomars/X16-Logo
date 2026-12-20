# 18. Talking to the user

So far your programs have talked and you've listened. Now they can ask
questions and use your answers.

## Asking a question

`readword` waits for you to type something and press Return, and gives
back what you typed as one word:

```logo
to hello
print [What is your name?]
make "name readword
print sentence [Hello,] :name
end
```

When you run it, the conversation looks like this, with your answer on
the second line:

```logo
hello
```
<!-- input: Ada -->

```text
What is your name?
Ada
Hello, Ada
```

`readlist` is the same, but gives back what you typed as a list of
words, which is handier for sentences:

```logo
to favourite
print [What do you like doing?]
make "answer readlist
print (sentence [I like] :answer [too!])
end
```

```logo
favourite
```
<!-- input: drawing with the turtle -->

```text
What do you like doing?
drawing with the turtle
I like drawing with the turtle too!
```

## A quiz

A quiz asks a question, reads the answer and checks it. This procedure
does one question, and outputs 1 for a right answer and 0 for a wrong
one, so the scores can be added up:

```logo
to question :q :right
print :q
ifelse equalp readword :right [print [Right!] output 1] [print sentence [No, it's] :right output 0]
end

to quiz
make "score 0
make "score :score + question [What is 7 times 8?] 56
make "score :score + question [What colour is colour 2?] "red
make "score :score + question [How many sides has a hexagon?] 6
print (sentence [You scored] :score [out of 3])
end
```

A game might go like this:

```logo
quiz
```
<!-- input: 56 -->
<!-- input: blue -->
<!-- input: 6 -->

```text
What is 7 times 8?
56
Right!
What colour is colour 2?
blue
No, it's red
How many sides has a hexagon?
6
Right!
You scored 2 out of 3
```

Logo doesn't mind capitals when it compares words, so `Red` and `RED`
count as right too.

## Guess the number

The computer thinks of a number from 1 to 100, and you guess. After
each guess it says "higher" or "lower". `guess` uses itself until you
get it right, counting the tries:

```logo
to guess :secret :tries
print [Your guess?]
make "g readword
if :g = :secret [print (sentence [Yes! It took you] :tries [tries.]) stop]
ifelse :g < :secret [print [Higher.]] [print [Lower.]]
guess :secret :tries + 1
end

to guessing.game
print [I'm thinking of a number from 1 to 100.]
guess (random 1 100) 1
end
```

```logo norun
guessing.game
```

To try the guessing part on its own, give `guess` a secret number
yourself, and the number of tries so far:

```logo
guess 63 1
```
<!-- input: 50 -->
<!-- input: 75 -->
<!-- input: 63 -->

```text
Your guess?
50
Higher.
Your guess?
75
Lower.
Your guess?
63
Yes! It took you 3 tries.
```

What's the best way to guess? Always try the middle of the numbers
that are left. You'll never need more than 7 guesses.

## A story with blanks

Ask for some words, then put them into a story. The results are often
silly:

```logo
to ask.for :kind
print sentence [Give me] :kind
output readlist
end

to story
make "animal ask.for [an animal:]
make "food ask.for [a food:]
make "place ask.for [a place:]
print (sentence [Once upon a time, a] :animal [ate so much] :food
       [that it had to lie down in] :place [for a week.])
end
```

```logo
story
```
<!-- input: hippo -->
<!-- input: custard -->
<!-- input: the library -->

```text
Give me an animal:
hippo
Give me a food:
custard
Give me a place:
the library
Once upon a time, a hippo ate so much custard that it had to lie down in the library for a week.
```

## Running what you type

`readlist` gives back a list, and `run` (from chapter 14) runs a list
of instructions. Together they let a program take instructions from
you:

```logo
to turtle.helper
print [Tell the turtle what to do, or type done.]
make "orders readlist
if equalp :orders [done] [stop]
run :orders
turtle.helper
end
```

```logo
cs
turtle.helper
```
<!-- input: fd 50 rt 90 -->
<!-- input: repeat 3 [fd 50 rt 90] -->
<!-- input: done -->

That's a tiny version of what Logo itself does at the `?` prompt: read
a line, run it, and ask again.

## Things to try

- Add more questions to the quiz, and make it say "Well done!" for a
  full score.
- Make the guessing game tell you when you're very close (within 5).
- Make a quiz that asks times-table questions with random numbers:
  `question (sentence [What is] :a [times] :b [?]) :a * :b`.
- Write a story of your own with five blanks.
- Make `turtle.helper` count how many orders it was given, and print
  the count at the end.
