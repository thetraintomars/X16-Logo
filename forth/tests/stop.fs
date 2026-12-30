\ stop.fs: the STOP key (resident.s r_keyhdl): Ctrl+C or Pause/Break
\ stops a word at its next loop pass, or in MS or KEY, with "Stopped".
\ x16emu's typed keys never reach the key handler, so the test build
\ simulates the press: n $4FF C! has the key handler see Pause/Break n
\ interrupts (60ths of a second) later (resident.s r_teststop)
: spin begin again ;
5 $4ff c! spin
.( spin stopped) cr
\ the data stack is emptied, and the next line runs as ever
: up 0 begin 1+ again ;
1 2 3 4 $4ff c! up
depth . cr
\ a counted loop, and the words around it
: counted 0 30000 0 do 30000 0 do i + loop loop ;
4 $4ff c! counted
\ MS waits, and stops too
: waits 20000 ms ;
4 $4ff c! waits
\ and KEY, waiting for a key
4 $4ff c! key
\ CATCH sees -28 (user interrupt), and then the loop runs on
: caught ['] spin catch ;
4 $4ff c! caught . cr
: five 0 5 0 do 1+ loop ;
five . cr
\ a word ending in RECURSE is a loop (; makes the call a jump): stopped too
: forever recurse ;
4 $4ff c! forever
