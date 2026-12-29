; forth.inc — constants shared by the Forth prototype's assembly files.
; Keep in step with forth.h.

CHROUT    = $FFD2

; the core's banks: FORTH.PRG's, or X16 Logo's (forth.h says more)
.ifdef FORTH_IN_LOGO
        .include "logo_forth_banks.inc"
.else
SYS_BANK  = 1           ; the interpreter and compiler (C)
SYS2_BANK = 2           ; start-up, number printing, error messages
SYS3_BANK = 3           ; the words written in C that don't compile
SYS4_BANK = 4           ; the compiling words that define or parse
SYS5_BANK = 5           ; the File Access word set
DICT0     = 19          ; the first code bank; xt bank index 0
DATA_BANK = 27          ; Forth's data space at $A000-$FFFF: banks 27-29
HDR_BANK  = 30          ; the word headers' fields (main.c struct htab)
NAME_BANK = 31          ; and their names
HASH_BANK = 32          ; and the names' hash (hdr18.c)
.endif
SYS6_BANK = 6           ; the X16's own words (graphics, ...)
; the data stack in zero page: FSTACK_SIZE bytes, DS_SPARE spare at each
; end (forth.h says more); inside X16 Logo 20 cells, as Logo leaves 58
; bytes of zero page
.ifdef FORTH_IN_LOGO
FSTACK_SIZE = 48
DS_SPARE  = 4
.else
FSTACK_SIZE = 72
DS_SPARE  = 8
.endif
MAXW      = 1000        ; words at most (struct htab's arrays)
F_HIDDEN  = 16          ; a header flag: being defined
S2_FIRST  = 48          ; fsys.h: words from here to 63 are bank 2's
S4_FIRST  = 64          ; fsys.h: words from here to 127 are bank 4's
S5_FIRST  = 192         ; from here to 255 bank 5's (128-191: bank 3)
SYS8_BANK = 8           ; the sound words
SYS9_BANK = 9           ; the song words
SYS11_BANK = 11         ; the turtle words
SYS16_BANK = 16         ; the sprite words, the motion, the moving turtles
X_SETPIXEL = 5          ; fsys.h's numbers for fx16.s's fast pixels (sys6.c
X_PIXEL   = 6           ;   checks them)
X8_FIRST  = 64          ; fsys.h: f_x16's words from here are bank 8's,
X9_FIRST  = 128         ; from here bank 9's,
XS_FIRST = 160         ; from here bank 13's (the sprites),
X11_FIRST = 192         ; and from here bank 11's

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
ERR_FARADDR = 33        ; F@ ... FFILL: no such bank

S_DOES_RT = 148         ; (does): fsys.h's number for it, checked there
