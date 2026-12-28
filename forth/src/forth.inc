; forth.inc — constants shared by the Forth prototype's assembly files.
; Keep in step with forth.h.

CHROUT    = $FFD2

SYS_BANK  = 1           ; the interpreter and compiler (C)
SYS3_BANK = 3           ; the words written in C that don't compile
SYS4_BANK = 4           ; the compiling words that define or parse
SYS5_BANK = 5           ; the File Access word set
DICT0     = 6           ; the first code bank; xt bank index 0
DATA_BANK = 14          ; Forth's data space at $A000-$BFFF
S2_FIRST  = 48          ; fsys.h: words from here to 63 are bank 2's
SYS2_BANK = 2
S4_FIRST  = 64          ; fsys.h: words from here to 127 are bank 4's
S5_FIRST  = 192         ; and from here to 255 bank 5's (128-191: bank 3)

LOOP_MAX  = 15          ; DO loops nested at most
RS_LOW    = $38         ; the 6502 stack pointer may not go below this:
                        ; 56 bytes are kept for interrupts, as Logo keeps

ERR_LOOPS  = 1
ERR_DIV0   = 2
ERR_RSTACK = 3
ERR_DSOVER = 4
ERR_DSUNDER = 5
ERR_THROW  = 18         ; a THROW of the number in f_throw
ERR_DEFERUNSET = 23     ; a DEFER word run before IS

S_DOES_RT = 148         ; (does): fsys.h's number for it, checked there
