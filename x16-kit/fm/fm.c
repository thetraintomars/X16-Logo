/* fm.c — the FM queue's C side and PLAY's buffer, on the X16: FM_BANK if
   defined (fm_place.h). Part of x16-kit (MIT licence; see README.md).
   From X16 Logo's x16/sndbank.c. The queue's other side is fm_task.S,
   the ROM calls fm_rom.S. */
#include "fm_place.h"
#if defined(__mos__)
#if defined(FM_BANK)
FM_PLACE(FM_BANK)
/* the queue's data in the same bank: the task reads it with the bank
   mapped */
#define FMQ __attribute__((section(".bank" FM_STR(FM_BANK) ".data.fmq")))
#else
#define FMQ
#endif

#include "fm.h"
#include "vsync.h"

#define FM_SEI() __asm__ volatile("sei" ::: "memory")
#define FM_CLI() __asm__ volatile("cli" ::: "memory")

/* Same rules as psg's queue: C writes an entry, then moves fmq_tail
   past it; the task takes from fmq_head. */
FMQ volatile uint8_t fmq_kc[FM_BG_QUEUE] = {0}, fmq_tl[FM_BG_QUEUE] = {0},
                     fmq_th[FM_BG_QUEUE] = {0};
FMQ volatile uint8_t fmq_head = 0, fmq_tail = 0, fm_busy = 0;
FMQ volatile uint16_t fm_ticks = 0;
void fm_keyoff(void); /* fm_task.S: let go of FM_BG_CHANNEL's note */

#if defined(FM_TEXT)
char *fm_text(void) { return (char *)FM_TEXT; }
#else
/* resident (low RAM, as the ROM's player wants), named for fm_rom.S */
char fm_text_buf[FM_TEXT_MAX + 256] __attribute__((section(".bss.fm_text")));
char *fm_text(void) { return fm_text_buf; }
#endif

bool fm_bg_add(uint8_t kc, uint16_t ticks)
{
    uint8_t t, next;
    vs_install(); /* the dispatcher plays the queue (once) */
    t = fmq_tail;
    next = (uint8_t)((t + 1) & (FM_BG_QUEUE - 1));
    if (next == fmq_head)
        return false;
    fmq_kc[t] = kc;
    fmq_tl[t] = (uint8_t)ticks;
    fmq_th[t] = (uint8_t)(ticks >> 8);
    fmq_tail = next; /* last: the entry is complete */
    return true;
}

bool fm_bg_busy(void) { return vs_on && (fmq_head != fmq_tail || fm_busy); }

void fm_bg_patch(uint8_t patch) { fm_patch(FM_BG_CHANNEL, patch); }

__attribute__((noinline)) void fm_bg_quiet(void)
{
    FM_SEI();
    fmq_head = fmq_tail;
    fm_ticks = 0;
    fm_busy = 0;
    fm_keyoff();
    FM_CLI();
}
#endif
