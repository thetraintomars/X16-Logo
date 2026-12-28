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
\ the String word set
: s1 s" abcdefghij" ; : sp s" ab  " ;
sp -trailing nip . s"    " -trailing nip . s1 3 /string type space s1 -2 /string nip . cr
s1 s" def" compare . s1 s1 compare . s" abc" s" abd" compare . s" abd" s" abc" compare .
s" ab" s" abc" compare . s" abc" s" ab" compare . s" aB" s" ab" compare . cr
s1 s" def" search . type space s1 s" xyz" search . nip . s1 s" " search . nip . cr
create cbuf 20 allot cbuf 20 blank cbuf 3 type ." |" cr
s1 cbuf swap cmove cbuf cbuf 1+ 5 cmove cbuf 10 type space
s1 cbuf swap cmove cbuf cbuf 1+ 5 cmove> cbuf 10 type cr
: lit-s [ s1 ] sliteral ; lit-s type space lit-s drop s1 drop = . cr
\ UNESCAPE, REPLACES, SUBSTITUTE
create sb 40 allot
s" a%b%%c" sb unescape type cr
s" XY" s" one" replaces s" 42" s" two" replaces
s" [%one%|%two%|%three%|%%|%one]" sb 40 substitute . type cr
s" %one%%one%" sb 40 substitute . type space s" %%one%%" sb 40 substitute . type cr
s" Z" s" one" replaces s" %one%" sb 40 substitute . type space
s" %two%" s" two" replaces s" %two%" sb 40 substitute . type cr
s" abcd" sb 3 substitute . 2drop s" abcd" sb 4 substitute . type space
sb 10 sb 5 + 20 substitute . 2drop cr
\ substitution names match whatever their case
s" yes" s" MiXeD" replaces s" %mixed%" sb 40 substitute . type cr
\ MARKER trims REPLACES's names made after it
marker drop-names s" gone" s" three" replaces drop-names
s" %three%" sb 40 substitute . type cr
