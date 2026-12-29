/* edit_config.h — X16 Forth's settings for x16-kit/edit (its
   edit_place.h says what each means): the editor and its screen in bank
   14 (forth.h), its text in 5 banks from the allocator (fbank.c), its map at $14400
   as X16 Logo's, where Forth keeps its sprite images: those go to 2 banks
   from the allocator while the editor's screen is up (Tim, 2026-12-29).
   The keys are the KERNAL's, but in the test build the next bytes of
   TEST.IN (raw key codes, as Logo's edit test), so the tests type them.
   Files: sys8.c's EDIT words open file 3 for reading (CHKIN) or writing
   (CHKOUT) before ED_OP_LOAD or ED_OP_SAVE, so a byte is a CHRIN or a
   CHROUT. */
#ifndef FORTH_EDIT_CONFIG_H
#define FORTH_EDIT_CONFIG_H

#include <cbm.h>
#include <stdbool.h>
#include <stdint.h>

#include "forth.h" /* the banks */

#define EDIT_BANK 14
#define EDIT_TEXT_BANK0 forth_edit_bank() /* fbank.c: 5 banks, at the first EDIT */
#define EDIT_KEYS " F1 Help F2 Save F3 Cut F4 Copy F5 Paste F6 Find F8 Load F9 Save as F10 Quit"

extern uint8_t forth_ed_eof; /* sys8.c: the file being loaded has ended */
static inline int forth_ed_fgetc(void)
{
    if (forth_ed_eof)
        return -1;
    uint8_t c = cbm_k_chrin(), st = cbm_k_readst();
    if (st & 0x40)
        forth_ed_eof = 1; /* (c is the last byte) */
    return st & ~0x40 ? -1 : c;
}
#define EDIT_FGETC(h) ((void)(h), forth_ed_fgetc())
#define EDIT_FPUTC(h, c) ((void)(h), cbm_k_chrout((uint8_t)(c)), !(cbm_k_readst() & ~0x40))

#if defined(FORTH_TEST_FILE)
/* the test's keys: TEST.IN's next byte (file 2), -1 at its end */
extern uint8_t at_eof; /* main.c */
static inline int forth_ed_key(void)
{
    if (at_eof)
        return -1;
    cbm_k_chkin(2);
    uint8_t c = cbm_k_chrin();
    if (cbm_k_readst() & 0x40)
        at_eof = 1;
    cbm_k_clrch();
    return c;
}
#define EDIT_GETKEY() forth_ed_key()
#define EDIT_GETKEY_WAIT(t) ((void)(t), forth_ed_key())
#define EDIT_KEYP() 0
#define EDIT_WAIT(t) ((void)(t))
#endif

/* the sprite images out of the way while the screen is up (resident
   x16-kit/sprite, which maps the banks) */
void sprite_save_bank(uint32_t vram, uint8_t bank, uint16_t n);
void sprite_load_bank(uint32_t vram, uint8_t bank, uint16_t from, uint16_t n);
extern uint8_t sprites_up; /* sys16.c */
void forth_park(bool on); /* fcon.c: the images into 2 banks from the allocator, and back */
#define EDIT_ON_SCREEN(on) forth_park(on)

#endif
