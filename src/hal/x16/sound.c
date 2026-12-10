/* sound.c — VERA PSG tones (X16).
 *
 * PSG frequency word: SND_FREQ_WORD (hal.h).
 * Step 6 adds the YM2151 (via the ROM AUDIO bank) and an IRQ-driven queue.
 */
#include "hal/hal.h"
#include "vera.h"

#define PSG_PULSE 0x00
#define PSG_LR    0xC0   /* both speakers */

#if defined(LOGO_TEST_FILE)
/* Fletcher-style sum, as gfx_checksum: the voice, then the n register
   bytes read back from VRAM (so a write that went astray shows) */
static uint16_t sum1, sum2;
static void sum_regs(uint8_t voice, uint8_t first, uint8_t n)
{
    sum1 += voice;
    sum2 += sum1;
    vera_addr0(VRAM_PSG + voice * 4u + first, VERA_INC_1);
    while (n--) {
        sum1 += VERA.data0;
        sum2 += sum1;
    }
}
uint32_t snd_checksum(void) { return ((uint32_t)sum2 << 16) | sum1; }
#else
#define sum_regs(voice, first, n) ((void)0)
uint32_t snd_checksum(void) { return 0; }
#endif

void snd_tone(uint8_t voice, uint16_t hz, uint8_t volume)
{
    if (voice >= SND_VOICES)
        return;
    uint16_t fw = SND_FREQ_WORD(hz);
    vera_addr0(VRAM_PSG + voice * 4u, VERA_INC_1);
    VERA.data0 = (uint8_t)fw;
    VERA.data0 = (uint8_t)(fw >> 8);
    VERA.data0 = PSG_LR | (volume & 0x3F);
    VERA.data0 = PSG_PULSE | 0x3F;   /* 50% square wave */
    sum_regs(voice, 0, 4);
}

void snd_off(uint8_t voice)
{
    if (voice >= SND_VOICES)
        return;
    vera_addr0(VRAM_PSG + voice * 4u + 2, VERA_INC_0);
    VERA.data0 = 0;   /* volume 0, L/R off */
    sum_regs(voice, 2, 1);
}

void snd_shutdown_x16(void)
{
    for (uint8_t v = 0; v < SND_VOICES; ++v)
        snd_off(v);
}
