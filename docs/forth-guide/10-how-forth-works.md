# How Forth works

Forth is small enough to understand all the way down, and knowing how
it works makes it much more useful: you can add to the language itself,
not just write programs in it. This chapter opens it up.

## The dictionary

Every word Forth knows is in its *dictionary*: a list of names, each
with the code that does what the word does. When you type a line,
Forth takes it a word at a time (anything between spaces) and looks
each one up, newest first. If it finds the word, it runs it; if not, it
tries to read it as a number and puts the number on the stack; if that
fails too, you get "isn't defined".

Newest first is why redefining a word works: the new one is found
before the old. It is also why words already compiled keep the old
meaning: they don't look anything up again (chapter 3).

## Interpreting and compiling

Forth works in two states. *Interpreting*, at the prompt, it runs each
word as it finds it. `:` switches it to *compiling*: from then on, each
word found is added to the new word's code instead of being run, and a
number is compiled as "put this number on the stack". `;` finishes the
word and switches back. The variable `STATE` says which: 0 when
interpreting.

```forth
state ? cr
```

```text
0
```

X16 Forth compiles to the 6502's own machine code: a definition becomes
a short program the processor runs directly, the small words (`DUP`,
`+`, `@` and many more) copied in rather than called. That's a large
part of why it is fast.

## Immediate words

Some words must do their work *while* a definition is being compiled.
`IF` is one: it has to leave a gap for the jump that `THEN` fills in.
`(` is another: it skips the comment, so the comment's words never get
compiled. Words like these are *immediate*: they run even in the
compiling state. `IMMEDIATE`, after a definition, makes the newest word
immediate:

```forth
: say-hi ( -- )  ." [compiling!] " ; immediate
: test ( -- )  say-hi 1 . ;
test cr
```

```text
[compiling!]
1
```

`SAY-HI` ran once, while `TEST` was compiled, and isn't part of `TEST`
at all. Most programs never need immediate words; they're how Forth's
own `IF`, `DO` and `."` are made, and how you can make new ones.

`POSTPONE` is the other half: inside an immediate word it compiles a
word into the definition being made, instead of running it. This makes
`UNLESS`, an `IF` that goes ahead when its flag is false:

```forth
: unless ( flag -- )  postpone 0= postpone if ; immediate
: check ( n -- )  0> unless ." not positive" then cr ;
-5 check
```

```text
not positive
```

## Words as numbers: ' and EXECUTE

`'` (a tick) finds the next word in the dictionary and gives its
*execution token*, a number standing for the word, without running it.
`EXECUTE` ( xt -- ) runs a word from its token:

```forth
: hello ( -- )  ." hello" cr ;
' hello execute
```

```text
hello
```

So a word can be kept in a variable, or passed to another word to run,
as `CATCH` did in chapter 9:

```forth
: twice ( xt -- )  dup execute execute ;
' hello twice
```

```text
hello
hello
```

## DEFER and IS

`DEFER` makes a word whose action is set, and can be changed, later
with `IS`. Words that use it get whatever it is doing at the time:

```forth
defer greet
: polite ( -- )  ." Good morning." cr ;
: casual ( -- )  ." Hi!" cr ;
' polite is greet
: arrive ( -- )  greet ;
arrive
' casual is greet
arrive
```

```text
Good morning.
Hi!
```

`ARRIVE` was compiled once, but does something different each time
`GREET`'s action changes.

## Making defining words: CREATE and DOES>

`VARIABLE` and `CONSTANT` are *defining words*: words that make words.
You can make your own with `CREATE` and `DOES>`. The part before
`DOES>` runs when the new word is made, setting up its memory; the part
after runs whenever the new word is used, with the address of that
memory on the stack.

Here is `CONSTANT` written in Forth:

```forth
: my-constant ( n "name" -- )  create ,  does> ( -- n ) @ ;
42 my-constant answer
answer .
```

```text
42
```

`CREATE` makes `ANSWER` and `,` stores 42 in it; whenever `ANSWER` runs,
the `DOES>` part fetches the 42. A defining word that makes counters,
each counting up by one every time it is used:

```forth
: counter ( "name" -- )  create 0 ,  does> ( -- n ) dup @ 1+ dup rot ! ;
counter visits
visits . visits . visits .
counter other
other .
```

```text
1 2 3
1
```

Each counter has its own memory, so `VISITS` and `OTHER` count
separately.

## A word using itself: RECURSE

A definition can't use its own name (it isn't in the dictionary until
`;`), so `RECURSE` stands for "this word". A word that calls itself
must stop somewhere:

```forth
: factorial ( n -- n! )  dup 1 > if dup 1- recurse * then ;
6 factorial .
```

```text
720
```

`FACTORIAL` of n is n times the factorial of n-1, down to 1, which is
itself. Without the test it would call itself for ever. Each call
remembers where to go back to on the *return stack*, which Forth keeps
apart from the stack of numbers; when it is full, Forth stops the word:

```forth error
: deeper ( -- )  recurse 1 drop ;
deeper
```

```text
Return stack full (calls nested too deep)
```

One kind of recursion never fills it. When a word's very last action is
a call, X16 Forth compiles a jump instead (nothing is left to do after
it, so there is nowhere to come back to). A word ending in `RECURSE` is
then really a loop, and runs until it is stopped, with Ctrl+C:

```forth norun
: forever ( -- )  ." again " recurse ;
forever
```

## Things to try

1. Write `ARRAY` ( n "name" -- ) with `CREATE` and `DOES>`, making an
   array of n cells whose name takes an index and gives an address:
   `5 array marks  3 marks !`.
2. Make a `DEFER`ed `SHOW` that prints numbers either in decimal or in
   hex, and change it with `IS`.
3. Write `REPEAT-WORD` ( n xt -- ) that runs a word n times.
4. Use `RECURSE` to print the digits of a number one per line, the
   first digit first.
