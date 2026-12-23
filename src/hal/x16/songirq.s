; songirq.s — the song player's 60 Hz task (code bank 23, with the
; patterns and prims/song.c's sg_* state): counts down to each step,
; moves through the song's patterns, and hands each step's notes to the
; voices' task (voiceirq.s, bank 22, run just after this) through golden
; RAM: mb_n bytes in mb, 4 a note (song.h). vsync.s's vs_irq calls
; song_task with bank 23 mapped, interrupts off; the rules for tasks are
; in vsync.s. song.c's song_tick does the same on the host, step for
; step: keep the two alike.
;
; A row is read through an absolute,y load whose address is written into
; the instruction (this code is in RAM): no zero page is needed.
;
; Uses A, X and Y (vs_irq saves them).

        .globl sg_on, sg_beats, mb_n, mb, sg_fade, kit_pool, kit_need
kit_pool    = $04E7             ; the drum kit's FM channels (song.h)
kit_need    = $04E8             ; [8]: the drums the patterns use
sg_on       = $04A0             ; memmap.h: 1 while a song plays
sg_beats    = $04A1             ; its beats so far, for WHEN [beat]
sg_fade     = $04E6             ; FADE: how much quieter its notes are, 0-63
mb_n        = $04A5             ; bytes of notes in mb
mb          = $04A6             ; [16][4]: voice (+$80: let go), lo, hi, d
MB_SIZE     = 64

        .section .bank23.text.songirq,"ax",@progbits
        .globl song_task, sg_load
        .weak __song_store              ; logo.ld (not SELFTEST.PRG's)
song_task:
        lda sg_on
        beq 9f
        lda mt_waitonly         ; test builds: only while WAIT (or TONE)
        beq 1f                  ; waits, as the voices' task
        lda mt_inwait
        bne 1f
9:      rts
1:      lda fd_on               ; FADE: fd_acc += its step, to 63 * 256
        beq 2f
        clc
        lda fd_acc_lo
        adc fd_st_lo
        sta fd_acc_lo
        lda fd_acc_hi
        adc fd_st_hi
        bcs 3f
        cmp #63
        bcs 3f
        sta fd_acc_hi
        sta sg_fade
        bra 2f
3:      jmp fd_end
2:      dec sg_acc_hi           ; a frame: acc -= 256
        lda sg_acc_hi
        bmi step                ; below 0
        bne 9b                  ; still above 0
        lda sg_acc_lo
        bne 9b
step:   clc                     ; acc += a step's length
        lda sg_acc_lo
        adc sg_len_lo
        sta sg_acc_lo
        lda sg_acc_hi
        adc sg_len_hi
        sta sg_acc_hi
        lda sg_step             ; the pattern's end?
        cmp sg_nsteps
        beq advance
        lda sg_next             ; NEXTPATTERN, at a beat?
        beq 8f
        lda sg_step
        and #3
        beq advance
8:      jmp row
advance:
        ldx sg_ntr              ; the voices playing, to let go of those
        stx o_ntr               ; the next pattern doesn't have (a voice
1:      dex                     ; it has holds its note on a -)
        bmi 1f
        lda sg_vc,x
        sta o_vc,x
        bra 1b
1:      stz sg_next
        lda sg_pend             ; a song waiting (not while fading: it
        beq 2f                  ; waits for the fade's end)?
        lda fd_on
        bne 2f
        jsr take_pend
        bra load
2:      inc sg_ent              ; the next pattern
        lda sg_ent
        cmp sg_n
        bcc load
        lda sg_loop
        bne 3f
        lda fd_on               ; the song's end, fading: as the fade's
        beq 4f
        jmp fd_end
4:      jsr release_all         ; the song's end
        stz sg_on
        rts
3:      stz sg_ent
load:   ldx sg_ent
        lda sg_list,x
        jsr sg_load
        stz sg_d                ; (a let go has no volume)
        ldy o_ntr               ; let go of the old voices not in it
4:      dey
        bmi row
        lda o_vc,y
        ldx sg_ntr
5:      dex
        bmi 6f
        cmp sg_vc,x
        bne 5b
        bra 4b                  ; in it: its first step says
6:      ora #$80
        jsr post
        bra 4b
row:    lda sg_step             ; a beat?
        and #3
        bne 1f
        inc sg_beats
        lda #1
        sta ev_any              ; WHEN [beat] is the Logo side's
1:      lda sg_ptr_lo           ; the row's address into the loads
        sta rd_lo+1
        sta rd_hi+1
        sta rd_d+1
        lda sg_ptr_hi
        sta rd_lo+2
        sta rd_hi+2
        sta rd_d+2
        ldx #0                  ; track
        ldy #0                  ; its 2 or 3 bytes in the row
tloop:  cpx sg_ntr
        beq tdone
rd_lo:  lda $FFFF,y             ; (address written above)
        sta sg_lo
        iny
rd_hi:  lda $FFFE,y
        sta sg_hi
        iny
        stz sg_d                ; a volume? (a pattern with any is 3 a step)
        lda sg_w
        beq 1f
rd_d:   lda $FFFD,y
        sta sg_d
        iny
1:      lda sg_hi
        and sg_lo               ; hold ($FF $FF): nothing to do
        cmp #$FF
        beq tnext
        lda sg_vc,x             ; muted?
        jsr is_muted
        bne tnext
        lda sg_lo               ; rest (0 0): let go
        ora sg_hi
        bne 2f
        lda sg_vc,x
        ora #$80
        bra 3f
2:      lda sg_vc,x
3:      jsr post
tnext:  inx
        bra tloop
tdone:  tya                     ; the next row: ptr += 2 * tracks
        clc
        adc sg_ptr_lo
        sta sg_ptr_lo
        bcc 1f
        inc sg_ptr_hi
1:      inc sg_step
        rts

; take_pend: the song waiting becomes the song, from its first pattern
; (sg_load next). Uses A and X.
take_pend:
        ldx sg_pn
        stx sg_n
1:      dex
        lda sg_plist,x
        sta sg_list,x
        txa
        bne 1b
        lda sg_ploop
        sta sg_loop
        stz sg_pend
        stz sg_ent
        rts

; fd_end: the fade is over: the pattern's voices are cut (silenced at
; once, not let go: their release would sound at full volume), and the
; song waiting starts, or the song stops.
fd_end:
        lda #$FF                ; d $FF with a let go: cut
        sta sg_d
        ldx #0
1:      cpx sg_ntr
        beq 2f
        lda sg_vc,x
        ora #$80
        jsr post
        inx
        bra 1b
2:      stz fd_on
        stz sg_fade
        lda sg_pend
        bne 3f
        stz sg_on
        rts
3:      jsr take_pend
        stz sg_acc_lo           ; its first step in the next frame
        stz sg_acc_hi
        lda sg_list
        jmp sg_load

; is_muted: Z clear if voice A (0-23) is muted. Keeps X and Y.
is_muted:
        phy
        sta t_v
        and #7
        tay
        lda bits,y
        sta t_b
        lda t_v
        lsr
        lsr
        lsr
        tay
        lda sg_mute,y
        ply
        and t_b
        rts

; post: a note for the voices' task: voice byte A, then sg_lo, sg_hi,
; sg_d (dropped if the mailbox is full). Keeps X and Y.
post:
        phy
        ldy mb_n
        cpy #MB_SIZE
        bcs 1f
        sta mb,y
        lda sg_lo
        sta mb+1,y
        lda sg_hi
        sta mb+2,y
        lda sg_d
        sta mb+3,y
        tya
        clc
        adc #4
        sta mb_n
1:      ply
        rts

; release_all: let go of the pattern's voices. Uses A and X.
release_all:
        stz sg_d
        ldx #0
1:      cpx sg_ntr
        beq 2f
        lda sg_vc,x
        ora #$80
        jsr post
        inx
        bra 1b
2:      rts

; void sg_load(uint8_t pat /*A*/): pattern pat from its first step
; (also from song.c, interrupts off). Uses A, X and Y.
sg_load:
        sta sg_pat
        tax
        lda pd_ntr,x
        sta sg_ntr
        lda pd_steps,x
        sta sg_nsteps
        lda pd_w,x
        sta sg_w
        clc                     ; its table's address: the store + offset
        lda pd_lo,x
        adc #<__song_store
        sta vrd+1
        sta sg_ptr_lo
        lda pd_hi,x
        adc #>__song_store
        sta vrd+2
        sta sg_ptr_hi
        ldy #0                  ; its voices, first
1:      cpy sg_ntr
        beq 2f
vrd:    lda $FFFF,y             ; (address written above)
        sta sg_vc,y
        iny
        bra 1b
2:      tya                     ; then its rows
        clc
        adc sg_ptr_lo
        sta sg_ptr_lo
        bcc 3f
        inc sg_ptr_hi
3:      stz sg_step
        rts

bits:   .byte 1, 2, 4, 8, 16, 32, 64, 128

; The player's state, used by song.c too (see there). Here, not there,
; so SELFTEST.PRG (this task, without song.c) links.
        .section .bank23.data.songirq,"aw",@progbits
        .globl pd_lo, pd_hi, pd_ntr, pd_steps, pd_w, sg_w, sg_d
        .globl sg_ptr_lo, sg_ptr_hi, sg_step, sg_nsteps, sg_ntr, sg_vc, sg_pat
        .globl sg_ent, sg_n, sg_loop, sg_list, sg_pend, sg_pn, sg_ploop
        .globl sg_plist, sg_next, sg_acc_lo, sg_acc_hi, sg_len_lo, sg_len_hi
        .globl sg_mute, sg_lo, sg_hi, fd_on, fd_acc_lo, fd_acc_hi, fd_st_lo, fd_st_hi
PAT_MAX     = 16                ; song.c
TRK_MAX     = 8
SONG_MAX    = 32
pd_lo:      .fill PAT_MAX, 1, 0
pd_hi:      .fill PAT_MAX, 1, 0
pd_ntr:     .fill PAT_MAX, 1, 0
pd_steps:   .fill PAT_MAX, 1, 0
pd_w:       .fill PAT_MAX, 1, 0  ; 1: its steps have volumes (3 bytes)
sg_w:       .byte 0             ; the pattern playing's pd_w
sg_d:       .byte 0             ; the step's volume drop (63 - volume)
o_ntr:      .byte 0             ; the pattern before's voices (advance)
o_vc:       .fill TRK_MAX, 1, 0
fd_on:      .byte 0             ; FADE: 1 while fading
fd_acc_lo:  .byte 0             ; the fade so far * 256
fd_acc_hi:  .byte 0
fd_st_lo:   .byte 0             ; added each frame
fd_st_hi:   .byte 0
sg_ptr_lo:  .byte 0
sg_ptr_hi:  .byte 0
sg_step:    .byte 0
sg_nsteps:  .byte 0
sg_ntr:     .byte 0
sg_vc:      .fill TRK_MAX, 1, 0
sg_pat:     .byte 0
sg_ent:     .byte 0
sg_n:       .byte 0
sg_loop:    .byte 0
sg_list:    .fill SONG_MAX, 1, 0
sg_pend:    .byte 0
sg_pn:      .byte 0
sg_ploop:   .byte 0
sg_plist:   .fill SONG_MAX, 1, 0
sg_next:    .byte 0
sg_acc_lo:  .byte 0
sg_acc_hi:  .byte 0
sg_len_lo:  .byte $80           ; tempo 120: 7.5 frames a step
sg_len_hi:  .byte $07
sg_mute:    .fill 4, 1, 0          ; voices 0-23 and KIT_V
sg_lo:      .byte 0
sg_hi:      .byte 0
t_v:        .byte 0
t_b:        .byte 0
