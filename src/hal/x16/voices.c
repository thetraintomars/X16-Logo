/* voices.c — what Logo adds on the X16 to x16-kit's voices (psg's
 * voice_*, fm's fmv_*; settings src/psg_config.h, src/fm_config.h), in
 * code bank 22 (BANK_VOICES) with them: the drum kit, and the calls
 * that cover the voices and the song together (voices_busy,
 * voices_quiet, fmv_levels). voiceirq.s's voice_task plays the song's
 * notes and the kit's drums, then runs the kit's two voice tasks.
 */
#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#pragma clang section text = ".bank22.text" rodata = ".bank22.rodata"
#define VDATA __attribute__((section(".bank22.data.voices")))
#else
#define VDATA
#endif

#include "hal/hal.h"
#include "prims/song.h"
#include "sound.h"

/* noinline: reached through FAR (voices_busy_far, sound.c) */
__attribute__((noinline)) bool voices_busy(void)
{
    return sg_on || psgv_any() || fmv_any();
}

/* noinline: reached through FARV (voices_quiet_far, sound.c) */
__attribute__((noinline)) void voices_quiet(void)
{
    SEI();
    sg_on = 0;   /* no song (song.c), its notes not played */
    mb_n = 0;
    sg_fade = 0;
    CLI();
    fmv_quiet();
    psgv_quiet();
}

/* ---- the drum kit (hal.h) ---- */

/* the ROM's drums the patterns use, each a slot of KIT_REC bytes: its
   registers (kit_reg's order) as ym_setdrum leaves them, for voiceirq.s
   to load onto a kit channel */
#define KIT_REC 28
VDATA volatile uint8_t kit_sg[KIT_SLOTS] = {0},
    kit_ch[KIT_CHANNELS] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, kit_dirty = 0,
    kit_mg[KIT_MAPS] = {0}, kit_mv[KIT_MAPS] = {0}, kit_mlo[KIT_MAPS] = {0},
    kit_mhi[KIT_MAPS] = {0};   /* hal.h */
VDATA uint8_t kit_data[KIT_SLOTS * KIT_REC] = {0};

/* slot byte i's register, less the channel: $20, $38, then the four
   operators' $40-$F8 by 8, then the key code and fraction */
static uint8_t kit_reg(uint8_t i)
{
    if (i == 0)
        return 0x20;
    if (i == 1)
        return 0x38;
    if (i >= 26)
        return i == 26 ? 0x28 : 0x30;
    return (uint8_t)(0x40 + ((i - 2) << 3));
}

/* drum g into slot s: through voice 24's channel (PLAY's, which plays
   only while Logo waits for it), put back as it was after */
void fmv_kit_copy(uint8_t s, uint8_t g)
{
    const uint8_t ch = 7;
    uint8_t save[KIT_REC];
    for (uint8_t i = 0; i < KIT_REC; ++i)
        save[i] = fv_rom_read((uint8_t)(kit_reg(i) + ch));
    fv_rom_drum(ch, g);
    uint8_t *d = kit_data + s * KIT_REC;
    for (uint8_t i = 0; i < KIT_REC; ++i)
        d[i] = fv_rom_read((uint8_t)(kit_reg(i) + ch));
    for (uint8_t i = 0; i < KIT_REC; ++i)
        fv_rom_write(save[i], (uint8_t)(kit_reg(i) + ch));
}

/* channel ch is Logo's again (FMV_CLAIM, src/fm_config.h: before the
   kit's fmv_* change or play on it): if the kit loaded a drum on it,
   the ROM's copy of its registers (the instrument it should have) goes
   back into the chip */
void logo_kit_back(uint8_t ch)
{
    uint8_t bit = (uint8_t)(1u << ch);
    if (ch >= KIT_CHANNELS || !(kit_dirty & bit))
        return;
    SEI();
    kit_dirty = (uint8_t)(kit_dirty & ~bit);
    kit_ch[ch] = 0xFF;
    CLI();
    for (uint8_t i = 0; i < KIT_REC; ++i) {
        uint8_t r = (uint8_t)(kit_reg(i) + ch);
        fv_rom_write(fv_rom_read(r), r);
    }
    fmv_read_levels(ch);
    fm_cur[ch] = fm_att[ch];
}

/* noinline: from the stubs of PLAYSONG and LOOPSONG (prims/voices.c),
   as PLAY and BGPLAY load instruments without fmv_instrument. A channel
   with a kit's drum keeps the drum's levels (voiceirq.s's) if it is
   still the kit's (kit_pool), else gets its instrument back. */
__attribute__((noinline)) void fmv_levels(void)
{
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch) {
        uint8_t bit = (uint8_t)(1u << ch);
        if (ch < KIT_CHANNELS && (kit_dirty & bit)) {
            if (!(kit_pool & bit))
                logo_kit_back(ch);
        } else {
            fmv_read_levels(ch);
        }
    }
}
