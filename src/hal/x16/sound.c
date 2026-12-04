/* sound.c — VERA PSG tones (X16).
 *
 * PSG frequency word = Hz * 2^17 / 48828.125 ≈ Hz * 2.68435 ≈ Hz * 2749 / 1024.
 * Step 6 adds the YM2151 (via the ROM AUDIO bank) and an IRQ-driven queue.
 */
#include "hal/hal.h"
#include "vera.h"

#define PSG_PULSE 0x00
#define PSG_LR    0xC0   /* both speakers */

void snd_tone(uint8_t voice, uint16_t hz, uint8_t volume)
{
    if (voice >= SND_VOICES)
        return;
    uint16_t fw = (uint16_t)(((uint32_t)hz * 2749u) >> 10);
    vera_addr0(VRAM_PSG + voice * 4u, VERA_INC_1);
    VERA.data0 = (uint8_t)fw;
    VERA.data0 = (uint8_t)(fw >> 8);
    VERA.data0 = PSG_LR | (volume & 0x3F);
    VERA.data0 = PSG_PULSE | 0x3F;   /* 50% square wave */
}

void snd_off(uint8_t voice)
{
    if (voice >= SND_VOICES)
        return;
    vera_addr0(VRAM_PSG + voice * 4u + 2, VERA_INC_0);
    VERA.data0 = 0;   /* volume 0, L/R off */
}

void snd_shutdown_x16(void)
{
    for (uint8_t v = 0; v < SND_VOICES; ++v)
        snd_off(v);
}
