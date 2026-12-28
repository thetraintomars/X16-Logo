/* psg.c — PSG tones and the queue's C side, on the X16: PSG_BANK if
   defined (psg_place.h). Part of x16-kit (MIT licence; see README.md).
   From X16 Logo's x16/sndbank.c. The queue's other side is psg_task.S. */
#include "psg_place.h"
#if defined(__mos__)
#if defined(PSG_BANK)
PSG_PLACE(PSG_BANK)
#endif

#include <cx16.h>

#include "psg.h"
#include "vsync.h"

#define VRAM_PSG 0x1F9C0UL /* 4 bytes per voice */
#define PSG_SEI() __asm__ volatile("sei" ::: "memory")
#define PSG_CLI() __asm__ volatile("cli" ::: "memory")

/* the queue (psg_task.S): 16 entries */
#define BGQ_MASK 15
extern volatile uint8_t bgq_lo[16], bgq_hi[16], bgq_vol[16], bgq_tl[16], bgq_th[16];
extern volatile uint8_t bgq_head, bgq_tail, bg_busy;
extern volatile uint16_t bg_ticks;

static inline void psg_at(uint32_t a, uint8_t step)
{
    VERA.control = 0; /* ADDRSEL 0 */
    VERA.address = (uint16_t)a;
    VERA.address_hi = (uint8_t)((a >> 16) & 1) | step;
}

#if defined(PSG_CHECKSUM)
/* the voice, then n register bytes read back from VRAM (so a write that
   went astray shows); snd_sum_byte is resident (psg_res.c) */
__attribute__((noinline)) void snd_sum_regs(uint8_t voice, uint8_t first, uint8_t n)
{
    snd_sum_byte(voice);
    psg_at(VRAM_PSG + voice * 4u + first, VERA_INC_1);
    while (n--)
        snd_sum_byte(VERA.data0);
}
#endif

void snd_tone(uint8_t voice, uint16_t hz, uint8_t volume)
{
    uint16_t fw;
    if (voice >= SND_VOICES)
        return;
    fw = SND_FREQ_WORD(hz);
    psg_at(VRAM_PSG + voice * 4u, VERA_INC_1);
    VERA.data0 = (uint8_t)fw;
    VERA.data0 = (uint8_t)(fw >> 8);
    VERA.data0 = PSG_LR | (volume & 0x3F);
    VERA.data0 = PSG_PULSE | 0x3F; /* 50% square wave */
    snd_sum_regs(voice, 0, 4);
}

void snd_off(uint8_t voice)
{
    if (voice >= SND_VOICES)
        return;
    psg_at(VRAM_PSG + voice * 4u + 2, VERA_INC_0);
    VERA.data0 = 0; /* volume 0, speakers off */
    snd_sum_regs(voice, 2, 1);
}

/* noinline: reached through a FAR wrapper from resident code; inlined
   there, its calls into this bank would become direct ones */
__attribute__((noinline)) void snd_all_off(void)
{
    uint8_t v;
    for (v = 0; v < SND_VOICES; ++v)
        snd_off(v);
}

bool snd_bg_add(uint16_t hz, uint16_t ticks)
{
    uint8_t t, next;
    uint16_t fw;
    vs_install(); /* the dispatcher plays the queue (once) */
    t = bgq_tail;
    next = (uint8_t)((t + 1) & BGQ_MASK);
    if (next == bgq_head)
        return false;
    fw = hz ? SND_FREQ_WORD(hz) : 0;
    bgq_lo[t] = (uint8_t)fw;
    bgq_hi[t] = (uint8_t)(fw >> 8);
    bgq_vol[t] = hz ? (uint8_t)(PSG_LR | SND_VOLUME) : 0;
    bgq_tl[t] = (uint8_t)ticks;
    bgq_th[t] = (uint8_t)(ticks >> 8);
    bgq_tail = next; /* last: the entry is complete */
    return true;
}

bool snd_bg_busy(void) { return vs_on && (bgq_head != bgq_tail || bg_busy); }

__attribute__((noinline)) void psg_bg_quiet(void)
{
    PSG_SEI();
    bgq_head = bgq_tail;
    bg_ticks = 0;
    bg_busy = 0;
    PSG_CLI();
    snd_off(SND_BG_VOICE);
}
#endif
