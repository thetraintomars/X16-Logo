\ strings.fs: ." .( S" and EVALUATE
\ one blank after ." S" .( is skipped, the rest are kept
." one" ."   two" cr
.( three) .(   four) cr
: greet ." hello" ."   there" ; greet cr
\ S" compiled: the string is in data space
: name s" Forth" ; name type space name . cr
\ S" at the prompt: two buffers in turn
s" first" s" second" type space type cr
s" " . drop cr
\ EVALUATE: at the prompt, from a definition, nested, and the rest of
\ the line still runs
s" 2 3 +" evaluate . cr
: calc s" 6 7 *" evaluate ; calc . cr
: inner s" 10 20 +" evaluate ;
s" inner 1 +" evaluate . 99 . cr
\ EVALUATE can define words, and they stay
s" : tripled 3 * ;" evaluate 5 tripled . cr
\ a word defined across EVALUATE and the line after it
s" : half" evaluate 2 / ; 20 half . cr
\ an error inside EVALUATE stops the whole line
s" 1 nosuchword 2" evaluate 3 . cr
\ too long: S" at the prompt over 80, EVALUATE over 159
s" aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
create big 200 allot : bigeval big 160 evaluate ; bigeval
\ still fine afterwards
s" 4 5 *" evaluate . cr
