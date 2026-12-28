/* vsync.S — a 60 Hz interrupt dispatcher for the Commander X16: one
   handler, chained in front of the KERNAL one, that runs a program's
   background tasks once a frame. Part of x16-kit (MIT licence; see
   README.md). Assembled with the C preprocessor (a .S file), for the
   program's vsync_config.h.

   The program supplies two routines:
     vs_tasks        resident: one frame of its tasks (called on VSYNC
                     only, with the interrupted program's RAM bank saved:
                     it may map whatever banks its tasks are in)
     vs_tasks_reset  callable from VS_INSTALL_SECTION: the tasks' state
                     made ready, with interrupts off, before the first
                     frame
   and may set, in vsync_config.h:
     VS_INSTALL_SECTION  where vs_install goes (default resident)
     VS_OLD_VEC, VS_SAVE, VS_ON  low-RAM addresses for its variables (2,
                     4 and 1 bytes), so they cost no resident RAM; else
                     they are reserved here

   Rules for a task:
   - It runs with interrupts disabled, in the middle of whatever the main
     program was doing, so it must be short (a frame is 133,000 cycles at
     8 MHz; aim for a few thousand at most).
   - It may use A and X freely (the KERNAL saved them); it must save and
     restore Y and any zero page it uses.
   - A task that touches VERA calls vera_save first and vera_restore
     after: the main program may be half-way through a VERA access.
   - It talks to C only through variables each side writes alone (or
     with SEI around the C side writes).
   VERA raises other interrupts too (line, sprite collision, AFLOW): the
   tasks run only on VSYNC, as they count frames. */

#if defined(__has_include)
#if __has_include("vsync_config.h")
#include "vsync_config.h"
#endif
#endif
#if !defined(VS_INSTALL_SECTION)
#define VS_INSTALL_SECTION .text.vs_install
#endif

VERA_ADDR_L = $9F20
VERA_ADDR_M = $9F21
VERA_ADDR_H = $9F22
VERA_CTRL   = $9F25
VERA_ISR    = $9F27
RAM_BANK    = $00
CINV        = $0314                 ; the KERNAL IRQ vector

        .globl vs_on
#if defined(VS_OLD_VEC)
old_vec   = VS_OLD_VEC              ; [2] the KERNAL handler, to chain to
save_ctrl = VS_SAVE                 ; VERA state while a task uses port 0
save_l    = VS_SAVE + 1
save_m    = VS_SAVE + 2
save_h    = VS_SAVE + 3
vs_on     = VS_ON                   ; 1 while vs_irq is installed
#else
        .section .bss.vsync,"aw",@nobits
old_vec:   .zero 2
save_ctrl: .zero 1
save_l:    .zero 1
save_m:    .zero 1
save_h:    .zero 1
vs_on:     .zero 1
#endif

/* ---- resident --------------------------------------------------------- */

        .section .text.vsync,"ax",@progbits

/* void vs_remove(void): put the KERNAL handler back (at exit). Safe to
   call when not installed. */
        .globl vs_remove
vs_remove:
        lda vs_on
        beq 1f
        sei                         ; no interrupt while the vector is half-set
        lda old_vec
        sta CINV
        lda old_vec+1
        sta CINV+1
        stz vs_on
        cli
1:      rts

/* The interrupt entry (CINV points here once installed): on VSYNC, the
   program tasks, whatever RAM bank the interrupted program had mapped;
   then on to the KERNAL handler, which ends the interrupt (and clears
   the ISR bit). */
vs_irq:
        lda VERA_ISR
        and #1                      ; VSYNC?
        beq 9f                      ; another kind: only the KERNAL handler
        lda RAM_BANK                ; the interrupted program bank
        pha
        jsr vs_tasks
        pla
        sta RAM_BANK
9:      jmp (old_vec)

/* Save VERA CTRL and data port 0 address, and select port 0, for a task
   that writes VERA (the main program may be in the middle of an access
   through either port). Uses A. Resident, so a task in any bank may call
   it. */
        .globl vera_save
vera_save:
        lda VERA_CTRL
        sta save_ctrl
        and #$7E                    ; ADDRSEL = 0; never set bit 7 (reset)
        sta VERA_CTRL
        lda VERA_ADDR_L
        sta save_l
        lda VERA_ADDR_M
        sta save_m
        lda VERA_ADDR_H
        sta save_h
        rts

/* Put back what vera_save saved. Uses A. */
        .globl vera_restore
vera_restore:
        lda save_l                  ; ADDRSEL is still 0: port 0 address
        sta VERA_ADDR_L
        lda save_m
        sta VERA_ADDR_M
        lda save_h
        sta VERA_ADDR_H
        lda save_ctrl
        and #$7F
        sta VERA_CTRL               ; the caller ADDRSEL/DCSEL back
        rts

/* ---- VS_INSTALL_SECTION ----------------------------------------------- */

        .section VS_INSTALL_SECTION,"ax",@progbits

/* void vs_install(void): chain vs_irq in front of the KERNAL handler,
   once (later calls return at once), after vs_tasks_reset. */
        .globl vs_install
vs_install:
        lda vs_on
        bne 1f                      ; installed already
        sei                         ; no interrupt while the vector is half-set
        jsr vs_tasks_reset
        lda CINV                    ; remember the KERNAL handler ...
        sta old_vec
        lda CINV+1
        sta old_vec+1
        lda #<vs_irq                ; ... and put ours in front of it
        sta CINV
        lda #>vs_irq
        sta CINV+1
        lda #1
        sta vs_on
        cli
1:      rts
