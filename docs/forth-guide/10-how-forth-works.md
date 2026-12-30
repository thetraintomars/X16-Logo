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

While `:` is compiling, a word it finds is added to the new word, not
run. A few words can't work that way, and `IF` is the clearest one.
Take this word:

```forth
: check ( n -- )  0> if ." positive" then cr ;
5 check
-5 check
```

```text
positive

```

When `CHECK` runs with a number that isn't positive, it has to jump
over `." positive"` to whatever comes after `THEN`. A jump needs to
know where it goes, but Forth compiles one word at a time: when it
reaches `IF`, it hasn't seen `THEN` yet. So `IF` and `THEN` do their
work *while `CHECK` is being compiled*:

1. `IF` adds a "jump if the flag is false" to `CHECK`, with the place
   to jump to left blank, and keeps a note of where the blank is.
2. The words after it (`." positive"`) are compiled as usual.
3. `THEN` adds nothing to `CHECK` at all: it takes the note and fills in
   the blank with the place it has got to, just before `CR`.

So in `CHECK` itself there is no `IF` and no `THEN`, only a test and a
jump. Words like these, that run while a definition is compiled, are
*immediate*. It is also why `IF` only works inside a definition: at the
prompt there is no word being made to put a jump in.

```forth error
1 if ." yes" then
```

```text
if only works inside a definition
```

`(` is immediate too: it skips the comment, so the comment's words are
never compiled. `ELSE`, `DO`, `LOOP`, `BEGIN`, `UNTIL` and `."` are all
immediate words, which is how they can arrange jumps and text inside the
words you write.

You can make immediate words of your own. `IMMEDIATE`, straight after a
definition, makes that newest word immediate:

```forth
: say-hi ( -- )  ." [compiling!] " ; immediate
: test ( -- )  say-hi 1 . ;
test cr
```

```text
[compiling!]
1
```

The first line was printed as `TEST` was being *compiled*: `SAY-HI` ran
at once, the moment `:` found it, and nothing of it went into `TEST`.
Running `TEST` only prints the 1.

`POSTPONE` is the other half. Inside an immediate word, `POSTPONE IF`
means "don't do `IF`'s job now, but do it in the word being compiled,
as if `IF` itself had been written there". This makes `UNLESS`, an `IF`
that goes ahead when its flag is *false*:

```forth
: unless ( flag -- )  postpone 0= postpone if ; immediate
: warn ( n -- )  0> unless ." not positive" then cr ;
-5 warn
```

```text
not positive
```

Writing `UNLESS` inside `WARN` is the same as writing `0= IF`: `0=`
turns the flag round, and `IF` does the rest. Most programs never need
immediate words; they're how Forth's own `IF`, `DO` and `."` are made,
and how you can add new ones to the language.

## Words as numbers: ' and EXECUTE

Naming a word runs it. Sometimes you want to talk about a word *without*
running it: to keep it and run it later, or to give it to another word
to run. `'` (a tick, the apostrophe key) does this. It reads the next
word's name and, instead of running that word, puts a number on the
stack that stands for it, its *execution token*. `EXECUTE` ( xt -- )
takes a token and runs the word:

```forth
: hello ( -- )  ." hello" cr ;
' hello execute
```

```text
hello
```

`' HELLO` put HELLO's token on the stack without printing anything;
`EXECUTE` then ran it. On its own that is just a longer way to say
`HELLO`, but a token is a number, so it can go anywhere a number can:
into a variable, into a table, or to another word.

Into a variable, to be run later:

```forth
variable job
' hello job !
job @ execute
```

```text
hello
```

To another word, which runs it twice:

```forth
: twice ( xt -- )  dup execute execute ;
' hello twice
```

```text
hello
hello
```

`TWICE` doesn't know which word it runs; it does whatever it is given.
Here is a word that hands each of the numbers 1 to 5 to a word it is
given, so the same loop prints them, or their squares:

```forth
: each-number ( xt -- )  6 1 do i over execute loop drop ;
' . each-number cr
: square. ( n -- )  dup * . ;
' square. each-number cr
```

```text
1 2 3 4 5
1 4 9 16 25
```

`CATCH` in chapter 9 took a token in just this way: `' WORD CATCH`
runs the word and catches its errors.

Inside a definition, write `[']` instead of `'`. A `'` there would
wait until the word runs and then read a name from the line being typed;
`[']` takes the next name while compiling, and the word puts that token
on the stack each time it runs:

```forth
: hello-twice ( -- )  ['] hello twice ;
hello-twice
```

```text
hello
hello
```

A table of tokens makes a menu: a number chooses which word to run.
`,` (chapter 7) stores each token in the table, one cell each:

```forth
: say-yes ( -- )  ." yes" cr ;
: say-no ( -- )  ." no" cr ;
: say-maybe ( -- )  ." maybe" cr ;
create answers  ' say-yes ,  ' say-no ,  ' say-maybe ,
: answer ( n -- )  cells answers + @ execute ;
2 answer
0 answer
```

```text
maybe
yes
```

`2 ANSWER` fetches the third token in the table (counting from 0) and
runs that word. A game might keep a table like this with a word for
each key, or for each kind of enemy.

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
