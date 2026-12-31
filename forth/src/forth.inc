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
; The data stack: FSTACK_SIZE bytes, DS_SPARE spare at each end (forth.h
; says more). In zero page in FORTH.PRG; with FORTH_DS_ABS (inside X16
; Logo, whose compiler needs its zero page: 2026-12-29) in ordinary RAM,
; reached absolute,X. X is then the offset of the top in f_stack, not
; its zero page address. Every stack access is written DS+n,x: DS is 0
; for zero page (the very instructions as before) or f_stack; XS is
; what X is measured from (f_stack's zero page address, or 0), for
; comparing X. sty_s, lda_ind and sta_ind below are the three the
; 65C02 has no absolute,X form for.
FSTACK_SIZE = 72
DS_SPARE  = 8
.ifdef FORTH_IN_LOGO
FORTH_DS_ABS = 1
.endif
.ifdef FORTH_DS_ABS
DS = f_stack
XS = 0
.else
DS = 0
XS = f_stack
.endif

; sty n,x: through A, A and the flags kept, when the stack isn't in zero page
.macro sty_s n
.ifdef FORTH_DS_ABS
        php
        pha
        tya
        sta DS+\n,x
        pla
        plp
.else
        sty \n,x
.endif
.endm
; sty n,x where A and the flags are free after it (before the word's rts,
; or A loaded next): through A, 7 cycles, not sty_s's 21
.macro sty_a n
.ifdef FORTH_DS_ABS
        tya
        sta DS+\n,x
.else
        sty \n,x
.endif
.endm
; lda (n,x), sta (n,x): the cell copied to f_ip first (the carry kept)
.macro lda_ind n
.ifdef FORTH_DS_ABS
        lda DS+\n,x
        sta mos8(f_ip)
        lda DS+\n+1,x
        sta mos8(f_ip+1)
        lda (mos8(f_ip))
.else
        lda (\n,x)
.endif
.endm
.macro sta_ind n
.ifdef FORTH_DS_ABS
        pha
        lda DS+\n,x
        sta mos8(f_ip)
        lda DS+\n+1,x
        sta mos8(f_ip+1)
        pla
        sta (mos8(f_ip))
.else
        sta (\n,x)
.endif
.endm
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
ERR_FARADDR = 33        ; FAR@ ... FAR-FILL: no such bank
ERR_STOP   = 34         ; the STOP key (resident.s r_keyhdl, f_lim)

S_DOES_RT = 148         ; (does): fsys.h's number for it, checked there

; @'s and !'s cell, the bank already mapped: the address at 0,x replaced
; by the cell there (fetch_cell; Y changed), or 2,x stored there
; (store_cell; 0,x changed). In zero page the instructions as ever;
; absolute,X the address copied to f_ip once and (f_ip),y for the
; high byte, not lda_ind/sta_ind twice.
.macro fetch_cell
.ifdef FORTH_DS_ABS
        lda DS+0,x
        sta mos8(f_ip)
        lda DS+1,x
        sta mos8(f_ip+1)
        lda (mos8(f_ip))
        sta DS+0,x
        ldy #1
        lda (mos8(f_ip)),y
        sta DS+1,x
.else
        lda (0,x)
        tay
        inc 0,x
        bne 8f
        inc 1,x
8:      lda (0,x)
        sta 1,x
        sty 0,x
.endif
.endm
.macro store_cell
.ifdef FORTH_DS_ABS
        lda DS+0,x
        sta mos8(f_ip)
        lda DS+1,x
        sta mos8(f_ip+1)
        lda DS+2,x
        sta (mos8(f_ip))
        ldy #1
        lda DS+3,x
        sta (mos8(f_ip)),y
.else
        lda 2,x
        sta (0,x)
        inc 0,x
        bne 8f
        inc 1,x
8:      lda 3,x
        sta (0,x)
.endif
.endm
