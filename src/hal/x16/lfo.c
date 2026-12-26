/* lfo.c — SETWOBBLE, SETVIBRATO, SETTREMOLO on the X16 (2026-12-23):
 * the YM2151's LFO, which every FM voice shares, written through the
 * ROM (lfo.s). Code bank 21 (BANK_LFO, which had room; bank 22, the
 * voices', had none), reached through far.c's fmv_lfo (hal.h) from the
 * primitives (prims/voices.c) and voices.c.
 *
 * wob: each channel's PMS and AMS register ($38 + ch: vibrato << 4 |
 * tremolo), which Logo keeps, not the instrument's: some ROM patches
 * have their own, which would wobble hard once the depths are up, so
 * an instrument load puts the voice's back (FMV_PUT). wob_on:
 * the LFO's depths, PMD and AMD, are set on first use; until then the
 * LFO does nothing, as at boot. Fixed for now (Tim: until people ask):
 * PMD at the most, so vibrato's levels are about 0, 5, 10, 20, 50, 100,
 * 400 and 700 cents each way (level 5 measured in x16emu: 417-465 Hz
 * about 440); AMD at 42, a third, so tremolo's 1-3 swing about 8, 16
 * and 32 dB (at 127 they were 23, 46 and 70 measured: a chop, not a
 * tremolo). The speeds were measured too: 5 and 2 a second exactly.
 */
#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#pragma clang section text = ".bank21.text" rodata = ".bank21.rodata"
#define LDATA __attribute__((section(".bank21.data.lfo")))
#define LCONST __attribute__((section(".bank21.rodata.lfo")))   /* (LTO would
   merge an equal table of another bank: x16/voices.c has this one) */
#else
#define LDATA
#define LCONST
#endif

#include "core/bank.h"
#include "hal/hal.h"

void lfo_rom_write(uint8_t val, uint8_t reg);   /* lfo.s */
uint8_t lfo_rom_read(uint8_t reg);

static LDATA uint8_t wob[FM_VOICES] = {0};
static LDATA bool wob_on = false;

#if defined(LOGO_TEST_FILE)
void snd_sum_byte(uint8_t b);   /* x16/sound.c, resident */
/* a register as the ROM's copy has it, for the test checksum */
static void sum_reg(uint8_t reg)
{
    snd_sum_byte(reg);
    snd_sum_byte(lfo_rom_read(reg));
}
#else
#define sum_reg(reg) ((void)0)
#endif

/* channel ch's wobble into the chip; for tremolo, only the carriers
   (by the connection, $20 + ch's low 3 bits) follow the LFO: their
   AMS-EN bit, the top of D1R ($A0 + 8k + ch) */
static void lfo_put(uint8_t ch)
{
    static LCONST const uint8_t carriers[8] = {8, 8, 8, 8, 12, 14, 14, 15};
    lfo_rom_write(wob[ch], (uint8_t)(0x38 + ch));
    sum_reg((uint8_t)(0x38 + ch));
    if (!(wob[ch] & 3))
        return;
    uint8_t car = carriers[lfo_rom_read((uint8_t)(0x20 + ch)) & 7];
    for (uint8_t r = (uint8_t)(0xA0 + ch); r < 0xC0; r = (uint8_t)(r + 8), car >>= 1) {
        uint8_t d = lfo_rom_read(r) & 0x7F;
        lfo_rom_write(car & 1 ? (uint8_t)(d | 0x80) : d, r);
    }
}

static void start(void)
{
    if (wob_on)
        return;
    wob_on = true;
    lfo_rom_write(0x80 | 127, 0x19);   /* PMD */
    lfo_rom_write(42, 0x19);           /* AMD: a third (as below) */
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch)
        lfo_put(ch);   /* the instruments' own wobble off */
}

/* op FMV_WOBBLE: speed a in wobbles a second (0-52), wave b; the LFRQ
   register, an octave in its top 4 bits and 16ths of one in the low 4
   (MAME's ym2151: (16 + low) << high, 52.9 Hz at 255), each speed's
   nearest worked out once (hal.h). FMV_VIBRATO, FMV_TREMOLO: channel
   a's level b. FMV_PUT: channel a's wobble, after an instrument load. */
BANKED_ENTRY void lfo_op(uint8_t op, uint8_t a, uint8_t b)
{
    static LCONST const uint8_t lfrq[53] = FM_WOBBLE_LFRQ;
    if (op == FMV_PUT) {
        lfo_put(a);
        return;
    }
    start();
    if (op == FMV_WOBBLE) {
        lfo_rom_write(lfrq[a], 0x18);
        lfo_rom_write((uint8_t)((lfo_rom_read(0x1B) & 0xC0) | b), 0x1B);
        sum_reg(0x18);
        sum_reg(0x1B);
        return;
    }
    wob[a] = op == FMV_TREMOLO ? (uint8_t)((wob[a] & 0x70) | b)
                               : (uint8_t)((wob[a] & 3) | b << 4);
    lfo_put(a);
}
