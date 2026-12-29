; motion.s — the motion task: moves turtles by themselves (SETSPEED,
; SETVELOCITY), once a frame, from the 60 Hz dispatcher (vstasks.s), and
; checks WHEN's handlers.
;
; The moving is x16-kit/sprite's (sprite_motion.S, sprite_motion_frame),
; set up for Logo by src/sprite_config.h: for each moving turtle
;   1. position += velocity (fix16 += 8.16, in the motion table);
;   2. the edge mode: WRAP moves it a screen width/height back (and
;      notes how far, so the trail can be drawn unwrapped); FENCE stops
;      it where it was; WINDOW stops it at the coordinate limit;
;   3. its sprite to the new pixel (sprite attribute bytes 2-5), and
;      that pixel noted for WHEN [touching] (a hook: sprite_config.h);
;   4. with the pen down, a trail (the other hook): a line due (MT_PEND),
;      or every DOTN frames a dot's pixel into the ring. It never draws:
;      the Logo side does (services/motion.c motion_drain), between
;      instructions.
; The C version of the same steps is the kit's sprite_motion.c (the
; host's, with the hooks in services/motion_res.c); the golden test
; tests/motion.lg (its screen checksum included) holds them to the same
; results. See src/services/motion.h for the model, the table and who
; writes what.
;
; Where: in RAM bank 5 (MOTION_BANK) itself, after the turtle images
; (LOGO.BNK's bank 5 is the images, then this code and the kit's; the
; motion table lies over the images once they are in VRAM). The table is
; in bank 5, and code running from a bank can't map another, so the task
; lives with its table: vs_tasks maps bank 5 and calls motion_task after
; the other tasks; the dispatcher puts the interrupted program's bank
; back. (It was resident until Step 9d needed the low RAM.)
;
; Cost: ~20 cycles a frame per turtle not moving, ~250 per moving one
; (32 moving turtles: ~8,000 cycles, 6% of a frame).
;
; Then, Step 9d, the WHEN handlers the interrupt checks (events, below):
; touching, edge, every, click; a condition becoming true sets the
; handler's EV_FIRE and ev_any, and the Logo side runs it
; (services/when.c). The C version is motion_res.c events.
;
; Registers: A and X (the KERNAL saved them); Y is saved here. Zero page
; isn't touched: temporaries are in golden RAM.

RAM_BANK    = $00
MOTION_BANK = 5                 ; services/motion.h

; golden RAM (src/core/memmap.h); C reads and writes these directly
        .globl mt_on, mt_any, mt_waitonly, mt_inwait, ev_on, ev_logo, ev_any
mt_on       = $047D             ; 1 once a turtle has moved: run the task
mt_any      = $047E             ; 1: a trail is due (C draws, clears it)
mt_waitonly = $047F             ; 1 (test builds): move only during WAIT
mt_inwait   = $0480             ; 1 while hal_wait_ticks waits
                                ; $0481-$048C: the moving temporaries
                                ; (sprite_config.h SPRITE_MOTION_TEMP)
ev_on       = $048D             ; 1: a handler the interrupt checks exists
ev_logo     = $048E             ; 1: one the Logo side checks (KEY, OVER)
ev_any      = $048F             ; 1: a handler fired, or Logo should look
ms_clicks   = $0490             ; mouse presses so far (x16-kit/input)
ET          = $0481             ; [4] the events' temporaries (after moving)

; the motion table (services/motion.h): field f of turtle i (X register)
; is at MT + f*32 + i; the fields that move turtles are x16-kit/sprite's
; (sprite_config.h), the ones here the WHEN checks'
MT      = $A000
FLAGS   = MT + 0*32
MF_STOPPED = $20                ; FLAGS bit (motion.h; the kit's SM_STOPPED)
SP_XL   = MT + 48*32            ; each turtle's sprite centre and shown
SP_XH   = MT + 49*32            ;   (spr_note, and the kit's task: the
SP_YL   = MT + 50*32            ;   placed hook in sprite_config.h)
SP_YH   = MT + 51*32
SP_VIS  = MT + 52*32
EV_KIND = MT + 56*32            ; the handlers (16): kind ...
EV_A    = MT + 57*32            ;   turtle index
EV_B    = MT + 58*32            ;   second turtle index
EV_NL   = MT + 59*32            ;   EVERY's n
EV_NH   = MT + 60*32
EV_CL   = MT + 61*32            ;   EVERY's count; CLICK's last press count
EV_CH   = MT + 62*32
EV_ST   = MT + 63*32            ;   true last frame
EV_FIRE = MT + 64*32            ;   1: run it
EVK_TOUCH2 = 1                  ; kinds (services/motion.h EVK_*)
EVK_TOUCH1 = 2
EVK_EDGE   = 3
EVK_EVERY  = 4
EVK_CLICK  = 5

; the turtle images, first in bank 5 ($A000; spr_load_images copies
; them to VRAM at start-up)
        .section .bank5.images,"a",@progbits
        .incbin "x16-kit/turtle/sprites/TURTLES.BIN"

        .section .bank5.text.motion,"ax",@progbits

; void motion_task(void): one frame of motion, from vs_irq.
        .globl motion_task
motion_task:                    ; (only on VSYNC: vs_irq decides)
        lda mt_on               ; nothing moving and no handlers yet
        ora ev_on
        ora ev_logo
        beq 9f
        lda mt_waitonly         ; test builds: only while WAIT waits, so
        beq 1f                  ; results don't depend on timing
        lda mt_inwait
        beq 9f
1:      phy                     ; (vs_irq mapped bank 5 and restores the
                                ; caller's bank)
        jsr sprite_motion_frame ; the moving turtles (x16-kit/sprite)
        jsr events              ; the WHEN handlers
        ply
9:      rts

; ---- the WHEN handlers (services/when.c; C version motion_res.c events)
; For each handler (X = 15 down to 0) by kind: EVERY counts frames and
; fires every n; CLICK fires when the mouse task has counted a press;
; TOUCH2, TOUCH1 and EDGE work out whether their condition is true now,
; and fire when it is true now and wasn't last frame (EV_ST). Firing:
; EV_FIRE = 1 and ev_any = 1. Bank 5 is mapped (motion_task).
events:
        lda ev_logo             ; KEY and OVER are the Logo side's: tell
        beq 1f                  ; it to look, once a frame
        lda #1
        sta ev_any
1:      lda ev_on
        bne 2f
        rts
2:      ldx #15
ev_loop:
        lda EV_KIND,x
        bne 8f
        jmp ev_next             ; free (too far for a branch)
8:
        cmp #EVK_EVERY
        beq ev_every
        cmp #EVK_CLICK
        beq ev_click
        ldy EV_A,x              ; Y = the turtle (index 0-31)
        cmp #EVK_TOUCH2
        beq ev_t2
        cmp #EVK_TOUCH1
        beq ev_t1
        cmp #EVK_EDGE
        bne ev_next             ; KEY, OVER: the Logo side's
        lda FLAGS,y             ; EDGE: an edge stopped it (motion_set
        and #MF_STOPPED         ; clears this when it moves again)
        bra ev_now
ev_t2:  stx ET+2                ; TOUCH2: turtles A and B
        lda EV_B,x
        tax
        jsr touch               ; A = 1 if they overlap
        ldx ET+2
        bra ev_now
ev_t1:  stx ET+2                ; TOUCH1: turtle A and any other
        ldx #31
3:      stx ET+3
        cpy ET+3                ; not itself
        beq 4f
        jsr touch
        bne 5f                  ; found one
4:      ldx ET+3
        dex
        bpl 3b
        lda #0
5:      ldx ET+2
ev_now: ; A: is the condition true now (nonzero)? Fire as it becomes true.
        cmp #0                  ; (the ldx before here changed the flags)
        beq 6f
        lda EV_ST,x
        bne ev_next             ; still true: fired already
        lda #1
        sta EV_ST,x
        bra ev_fire
6:      sta EV_ST,x             ; false (A = 0)
        bra ev_next
ev_every:                       ; EVERY: count; at n, fire and start again
        inc EV_CL,x
        bne 7f
        inc EV_CH,x
7:      lda EV_CL,x
        cmp EV_NL,x
        lda EV_CH,x
        sbc EV_NH,x
        bcc ev_next             ; count < n
        stz EV_CL,x
        stz EV_CH,x
        bra ev_fire
ev_click:                       ; CLICK: a press since this handler last saw
        lda ms_clicks
        cmp EV_CL,x
        beq ev_next
        sta EV_CL,x
ev_fire:
        lda #1
        sta EV_FIRE,x
        sta ev_any
ev_next:
        dex
        bmi 9f
        jmp ev_loop             ; (too far for a branch)
9:      rts

; touch: do turtles Y and X (indexes) overlap: both shown and their
; sprite centres less than 16 pixels apart each way (16x16 boxes)?
; A = 1 (and Z clear) if so, else A = 0 (Z set). Keeps X and Y.
touch:
        lda SP_VIS,y
        beq 9f
        lda SP_VIS,x
        beq 9f
        sec                     ; dx = x(Y) - x(X), 16-bit
        lda SP_XL,y
        sbc SP_XL,x
        sta ET
        lda SP_XH,y
        sbc SP_XH,x
        jsr near                ; |dx| < 16?
        bcs 9f
        sec                     ; dy likewise
        lda SP_YL,y
        sbc SP_YL,x
        sta ET
        lda SP_YH,y
        sbc SP_YH,x
        jsr near
        bcs 9f
        lda #1
        rts
9:      lda #0
        rts

; near: the 16-bit difference ET (low) : A (high) is within -15..15?
; Carry clear if so. Uses A and ET+1.
near:
        bpl 1f                  ; negative: negate it
        eor #$FF
        sta ET+1
        lda ET
        eor #$FF
        clc
        adc #1
        sta ET
        lda ET+1
        adc #0
1:      bne 2f                  ; high byte nonzero: far apart
        lda ET
        cmp #16                 ; carry set if >= 16
        rts
2:      sec
        rts
