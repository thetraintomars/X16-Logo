/* song_task.S — the song player's 60 Hz task (x16-kit/vsync, whose
   rules it keeps): counts down to each step, moves through the song's
   patterns, and hands each step's notes to the mailbox (mb, song.h),
   which song_events.S plays on the voices, run just after this. In
   SONG_BANK if defined (song_place.h), with the patterns and song.c's
   state: the program's vs_tasks maps it before song_task. Part of
   x16-kit (MIT licence; see README.md). From X16 Logos x16/songirq.s.
   song.c's song_player_tick does the same on a PC, step for step: keep
   the two alike.

   A row is read through an absolute,y load whose address is written into
   the instruction (this code is in RAM): no zero page is needed.

   Uses A and X; keeps Y. */
#include "song_place.h"
#define SONG_SECT_(b) .bank##b.text.song_task
#define SONG_SECT(b) SONG_SECT_(b)
#define SONG_DSECT_(b) .bank##b.data.song_task
#define SONG_DSECT(b) SONG_DSECT_(b)
#if defined(SONG_BANK)
#define SONG_TEXT_SECTION SONG_SECT(SONG_BANK)
#define SONG_DATA_SECTION SONG_DSECT(SONG_BANK)
#else
#define SONG_TEXT_SECTION .text.song_task
#define SONG_DATA_SECTION .data.song_task
#endif
#if defined(SONG_STORE)
#define STORE SONG_STORE
        .weak SONG_STORE        /* (a program without the patterns links) */
#else
#define STORE song_store        /* song.c */
#endif

        .globl sg_on, sg_beats, mb_n, mb, sg_fade, kit_pool, kit_need
#if defined(SONG_STATE)
sg_on       = SONG_STATE        ; 1 while a song plays
sg_beats    = SONG_STATE + 1    ; its beats so far
mb_n        = SONG_STATE + 5    ; bytes of notes in mb
mb          = SONG_STATE + 6    ; [16][4]: voice (+$80: let go), lo, hi, d
sg_fade     = SONG_STATE + 70   ; how much quieter its notes are, 0-63
kit_pool    = SONG_STATE + 71   ; the drum kits FM channels
kit_need    = SONG_STATE + 72   ; [8]: the drums the patterns use
#else
        .section .bss.song_state,"aw",@nobits
sg_on:      .zero 1
sg_beats:   .zero 1
mb_n:       .zero 1
mb:         .zero 64
sg_fade:    .zero 1
kit_pool:   .zero 1
kit_need:   .zero 8
#endif
MB_SIZE     = 64

        .section SONG_TEXT_SECTION,"ax",@progbits
        .globl song_task, sg_load
song_task:
        lda sg_on
        bne 1f
9:      rts
1:      phy                     ; (a task keeps Y)
        jsr frame
        ply
        rts
frame:  lda fd_on               ; FADE: fd_acc += its step, to 63 * 256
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
        bne 9f                  ; still above 0
        lda sg_acc_lo
        bne 9f
        bra step
9:      rts
step:   clc                     ; acc += a steps length
        lda sg_acc_lo
        adc sg_len_lo
        sta sg_acc_lo
        lda sg_acc_hi
        adc sg_len_hi
        sta sg_acc_hi
        lda sg_step             ; the patterns end?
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
        stx o_ntr               ; the next pattern doesnt have (a voice
1:      dex                     ; it has holds its note on a -)
        bmi 1f
        lda sg_vc,x
        sta o_vc,x
        bra 1b
1:      stz sg_next
        lda sg_pend             ; a song waiting (not while fading: it
        beq 2f                  ; waits for the fades end)?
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
        lda fd_on               ; the songs end, fading: as the fades
        beq 4f
        jmp fd_end
4:      jsr release_all         ; the songs end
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
#if defined(SONG_BEAT_FLAG)
        lda #1
        sta SONG_BEAT_FLAG      ; the programs (Logo: WHEN [beat])
#endif
1:      lda sg_ptr_lo           ; the rows address into the loads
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

; fd_end: the fade is over: the patterns voices are cut (silenced at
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

; post: a note for the voices task: voice byte A, then sg_lo, sg_hi,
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

; release_all: let go of the patterns voices. Uses A and X.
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
        clc                     ; its tables address: the store + offset
        lda pd_lo,x
        adc #<STORE
        sta vrd+1
        sta sg_ptr_lo
        lda pd_hi,x
        adc #>STORE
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

; The players state, used by song.c too (see there).
        .section SONG_DATA_SECTION,"aw",@progbits
        .globl pd_lo, pd_hi, pd_ntr, pd_steps, pd_w, sg_w, sg_d
        .globl sg_ptr_lo, sg_ptr_hi, sg_step, sg_nsteps, sg_ntr, sg_vc, sg_pat
        .globl sg_ent, sg_n, sg_loop, sg_list, sg_pend, sg_pn, sg_ploop
        .globl sg_plist, sg_next, sg_acc_lo, sg_acc_hi, sg_len_lo, sg_len_hi
        .globl sg_mute, sg_lo, sg_hi, fd_on, fd_acc_lo, fd_acc_hi, fd_st_lo, fd_st_hi
PAT_MAX     = 16                ; song.h SONG_PATTERNS
TRK_MAX     = 8
SONG_MAX    = 32
pd_lo:      .fill PAT_MAX, 1, 0
pd_hi:      .fill PAT_MAX, 1, 0
pd_ntr:     .fill PAT_MAX, 1, 0
pd_steps:   .fill PAT_MAX, 1, 0
pd_w:       .fill PAT_MAX, 1, 0  ; 1: its steps have volumes (3 bytes)
sg_w:       .byte 0             ; the pattern playings pd_w
sg_d:       .byte 0             ; the steps volume drop (63 - volume)
o_ntr:      .byte 0             ; the pattern befores voices (advance)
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
