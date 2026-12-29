/* edit_buf.c — the editor's text, a gap buffer in RAM banks (edit.h),
   resident: it switches RAM banks to reach the text and puts the
   caller's bank back, so the editor itself may run from a code bank.
   On a PC the banks are an array. Part of x16-kit (MIT licence; see
   README.md). From X16 Logo's services/edbuf.c.

   The text is ED_SIZE bytes (4 banks): the characters before the cursor
   at [0, ed_gs), those after it at [ed_ge, ED_SIZE), free space between.
   The 5th bank, from ED_CLIP, is the clipboard and the text to find.
   Typing writes at ed_gs; moving the cursor moves characters across the
   gap one at a time. The banks are borrowed: nothing is kept in them
   between edits (X16 Logo lends the top of its evaluator stack). */
#include "edit.h"

uint16_t ed_gs, ed_ge; /* the gap */

#if defined(__mos__)
#if !defined(RAM_BANK)
#define RAM_BANK (*(volatile uint8_t *)0x00)
#endif
static uint8_t bank0;

static volatile uint8_t *at(uint16_t i)
{
    RAM_BANK = (uint8_t)(bank0 + (i >> 13));
    return (volatile uint8_t *)(0xA000u + (i & 0x1FFFu));
}

__attribute__((noinline)) uint8_t eb_get(uint16_t i)
{
    uint8_t saved = RAM_BANK;
    uint8_t c = *at(i);
    RAM_BANK = saved;
    return c;
}

__attribute__((noinline)) void eb_set(uint16_t i, uint8_t c)
{
    uint8_t saved = RAM_BANK;
    *at(i) = c;
    RAM_BANK = saved;
}

void edbuf_open(void)
{
    bank0 = (uint8_t)(EDIT_TEXT_BANK0);
    ed_gs = 0;
    ed_ge = ED_SIZE;
}
#else
static uint8_t text[ED_BANKS * 8192u];

uint8_t eb_get(uint16_t i) { return text[i]; }
void eb_set(uint16_t i, uint8_t c) { text[i] = c; }

void edbuf_open(void)
{
    ed_gs = 0;
    ed_ge = ED_SIZE;
}
#endif

void ed_putc(char c)
{
    if (ed_gs < ed_ge)
        eb_set(ed_gs++, (uint8_t)c);
}
