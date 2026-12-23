/* voices.c — the sound engine's PSG voices (X16), code bank 22
 * (BANK_VOICES): the hal.h voice_* calls. Each voice's state is in byte
 * arrays in this bank, which voiceirq.s's voice_task steps once a frame
 * from the 60 Hz dispatcher (vsync.s maps this bank for it). C sets a
 * note up with interrupts off and the task does the rest: the envelope,
 * the note's length, and the volume register. The frequency and wave
 * registers are written here when a note starts or the wave changes.
 *
 * The FM voices (fmv_*): the YM2151's channels, set up and started
 * through the ROM's audio bank (voicefm.s); voice_task counts each
 * timed note down and lets it go (fv_* arrays here).
 */
#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#pragma clang section text = ".bank22.text" rodata = ".bank22.rodata"
#define VDATA __attribute__((section(".bank22.data.voices")))
#else
#define VDATA
#endif

#include <cx16.h>

#include "hal/hal.h"
#include "prims/song.h"
#include "sound.h"
#include "vera.h"

/* The state voice_task reads (voiceirq.s names them too). phase: 0 free,
   1 attack, 2 decay, 3 sustain, 4 release. level: volume * 256. tk:
   ticks the note has left (0: held). last: the volume register as last
   written (V_REWRITE: write it next frame; $01 is never written, as a
   voice that sounds has a speaker bit set; $FF, used before
   2026-12-23, is full volume on both, so such a note's volume was
   never written). */
VDATA volatile uint8_t v_phase[VOICES] = {0}, v_lvl_lo[VOICES] = {0},
    v_lvl_hi[VOICES] = {0}, v_peak[VOICES] = {0}, v_sus[VOICES] = {0},
    v_ar_lo[VOICES] = {0}, v_ar_hi[VOICES] = {0}, v_dr_lo[VOICES] = {0},
    v_dr_hi[VOICES] = {0}, v_rr_lo[VOICES] = {0}, v_rr_hi[VOICES] = {0},
    v_tk_lo[VOICES] = {0}, v_tk_hi[VOICES] = {0}, v_last[VOICES] = {0};
VDATA volatile uint8_t v_pan[VOICES] = {
    PSG_LR, PSG_LR, PSG_LR, PSG_LR, PSG_LR, PSG_LR, PSG_LR, PSG_LR,
    PSG_LR, PSG_LR, PSG_LR, PSG_LR, PSG_LR, PSG_LR, PSG_LR, PSG_LR};
VDATA uint8_t v_wave[VOICES] = {
    0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F,
    0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F};
VDATA volatile uint8_t v_on = 0;   /* 1 once a note has been started */

/* each voice's envelope for its next note (voice_shape), which
   voice_start and the song's notes (voice_task) copy */
#define V16(x) {x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x}
VDATA uint8_t t_peak[VOICES] = V16(63), t_sus[VOICES] = V16(63),
    t_ar_lo[VOICES] = {0}, t_ar_hi[VOICES] = V16(VOICE_NOW >> 8),
    t_dr_lo[VOICES] = {0}, t_dr_hi[VOICES] = V16(VOICE_NOW >> 8),
    t_rr_lo[VOICES] = {0}, t_rr_hi[VOICES] = V16(VOICE_NOW >> 8);

/* FM: state 0 free, 1 timed (tl/th ticks left), 2 held. kf: the next
   note's KF register, for voicefm.s. pan: ym_setpan's 1-3, put back
   after an instrument is loaded (a patch has its own). */
VDATA volatile uint8_t fv_state[FM_VOICES] = {0}, fv_tl[FM_VOICES] = {0},
    fv_th[FM_VOICES] = {0};
VDATA uint8_t fv_kf = 0;

/* FM levels for the song's notes (2026-12-23), which voiceirq.s writes
   to the chip itself (the interrupt can't call the ROM): base, the four
   operators' TL registers as the instrument has them (M1 M2 C1 C2, from
   the ROM's copy, which leaves the volume out); car, which of the four
   are carriers (bit k), the ones a volume changes; att, SETVOLUME's
   attenuation (0 loud .. $7F silent); cur, the attenuation the carriers
   have in the chip now. fmv_levels reads base and car. */
VDATA volatile uint8_t fm_base[FM_VOICES * 4] = {0}, fm_car[FM_VOICES] = {0},
    fm_att[FM_VOICES] = {0}, fm_cur[FM_VOICES] = {0};

/* FADE (voiceirq.s): $80 while a voice's note is the song's, which
   sg_fade makes quieter (a PSG level less it; FM: fm_na, the note's
   attenuation, plus it) */
VDATA volatile uint8_t v_song[VOICES] = {0}, fm_song[FM_VOICES] = {0},
    fm_na[FM_VOICES] = {0};
VDATA uint8_t fv_pan[FM_VOICES] = {3, 3, 3, 3, 3, 3, 3, 3};
void fv_rom_play(uint8_t ch, uint8_t midi);   /* voicefm.s */
void fv_rom_patch(uint8_t ch, uint8_t patch);
void fv_rom_atten(uint8_t ch, uint8_t atten);
void fv_rom_pan(uint8_t ch, uint8_t pan);
void fv_rom_release(uint8_t ch);
uint8_t fv_rom_read(uint8_t reg);
void fv_put(uint8_t data, uint8_t reg);       /* voiceirq.s */

#if defined(LOGO_TEST_FILE)
/* the test checksum (sndbank.c's snd_sum_regs, which is in bank 11):
   the voice, then n registers read back from VRAM */
static void v_sum_regs(uint8_t voice, uint8_t first, uint8_t n)
{
    snd_sum1 += voice;
    snd_sum2 += snd_sum1;
    vera_addr0(VRAM_PSG + voice * 4u + first, VERA_INC_1);
    while (n--) {
        snd_sum1 += VERA.data0;
        snd_sum2 += snd_sum1;
    }
}
/* an FM note: the voice (17-24 as 16-23), then its key code and
   fraction registers as the ROM wrote them (its copy: the chip can't
   be read back) */
static void fv_sum(uint8_t ch, uint8_t midi, uint8_t frac)
{
    (void)midi;
    (void)frac;
    uint8_t b[3] = {(uint8_t)(VOICES + ch), fv_rom_read((uint8_t)(0x28 + ch)),
                    fv_rom_read((uint8_t)(0x30 + ch))};
    for (uint8_t k = 0; k < 3; ++k) {
        snd_sum1 += b[k];
        snd_sum2 += snd_sum1;
    }
}
#else
#define v_sum_regs(voice, first, n) ((void)0)
#define fv_sum(ch, midi, frac) ((void)0)
#endif

#define SEI() __asm__ volatile("sei")
#define CLI() __asm__ volatile("cli")

static void put_wave(uint8_t v)
{
    vera_addr0(VRAM_PSG + v * 4u + 3, VERA_INC_0);
    VERA.data0 = v_wave[v];
    v_sum_regs(v, 3, 1);
}

void voice_wave(uint8_t v, uint8_t wave, uint8_t width)
{
    v_wave[v] = (uint8_t)(wave | (width & 0x3F));
    put_wave(v);
}

void voice_pan(uint8_t v, uint8_t pan)
{
    SEI();
    v_pan[v] = pan;
    v_last[v] = V_REWRITE;   /* the task writes the new speakers */
    CLI();
}

void voice_shape(uint8_t v, uint8_t peak, uint8_t sustain, uint16_t attack,
                 uint16_t decay, uint16_t release)
{
    SEI();   /* the song may start a note with it meanwhile */
    t_peak[v] = peak;
    t_sus[v] = sustain;
    t_ar_lo[v] = (uint8_t)attack;
    t_ar_hi[v] = (uint8_t)(attack >> 8);
    t_dr_lo[v] = (uint8_t)decay;
    t_dr_hi[v] = (uint8_t)(decay >> 8);
    t_rr_lo[v] = (uint8_t)release;
    t_rr_hi[v] = (uint8_t)(release >> 8);
    CLI();
}

void voice_start(uint8_t v, uint16_t freq, uint16_t ticks)
{
    vs_start();   /* the dispatcher, once (sound.c) */
    SEI();
    vera_addr0(VRAM_PSG + v * 4u, VERA_INC_1);
    VERA.data0 = (uint8_t)freq;
    VERA.data0 = (uint8_t)(freq >> 8);
    v_peak[v] = t_peak[v];
    v_sus[v] = t_sus[v];
    v_ar_lo[v] = t_ar_lo[v];
    v_ar_hi[v] = t_ar_hi[v];
    v_dr_lo[v] = t_dr_lo[v];
    v_dr_hi[v] = t_dr_hi[v];
    v_rr_lo[v] = t_rr_lo[v];
    v_rr_hi[v] = t_rr_hi[v];
    v_tk_lo[v] = (uint8_t)ticks;
    v_tk_hi[v] = (uint8_t)(ticks >> 8);
    v_lvl_lo[v] = 0;
    v_lvl_hi[v] = 0;
    v_last[v] = V_REWRITE;
    v_phase[v] = 1;
    v_song[v] = 0;   /* NOTE's, not the song's */
    v_on = 1;
    CLI();
    v_sum_regs(v, 0, 2);
    put_wave(v);
}

void voice_release(uint8_t v)
{
    SEI();
    if (v_phase[v] && v_phase[v] < 4) {
        v_tk_lo[v] = v_tk_hi[v] = 0;
        v_phase[v] = 4;
    }
    CLI();
}

bool voice_busy(uint8_t v) { return v_phase[v] != 0; }

uint8_t voice_level(uint8_t v)
{
    uint8_t l = v_phase[v] ? v_lvl_hi[v] : 0;
    if (v_song[v])   /* less the fade, as voiceirq.s writes it */
        l = l > sg_fade ? (uint8_t)(l - sg_fade) : 0;
    return l;
}

/* ---- FM voices ---- */

/* channel ch's levels (fm_base, fm_car) from the ROM's copy of the chip:
   the carriers by the connection, the low 3 bits of $20+ch */
static void levels(uint8_t ch)
{
    static const uint8_t carriers[8] = {8, 8, 8, 8, 12, 14, 14, 15};
    uint8_t car = carriers[fv_rom_read((uint8_t)(0x20 + ch)) & 7];
    uint8_t b[4];
    for (uint8_t k = 0; k < 4; ++k)
        b[k] = fv_rom_read((uint8_t)(0x60 + k * 8 + ch)) & 0x7F;
    SEI();
    for (uint8_t k = 0; k < 4; ++k)
        fm_base[ch * 4 + k] = b[k];
    fm_car[ch] = car;
    CLI();
}

/* noinline: from the stubs of PLAYSONG and LOOPSONG (prims/voices.c),
   as PLAY and BGPLAY load instruments without fmv_instrument */
__attribute__((noinline)) void fmv_levels(void)
{
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch)
        levels(ch);
}

void fmv_instrument(uint8_t ch, uint8_t patch)
{
    fv_rom_patch(ch, patch);   /* the ROM adds its attenuation, fm_att */
    fv_rom_pan(ch, fv_pan[ch]);
    fm_cur[ch] = fm_att[ch];
    levels(ch);
}

/* the ROM writes the carriers with attenuation a */
static void atten(uint8_t ch, uint8_t a)
{
    fv_rom_atten(ch, a);
    fm_cur[ch] = a;
}

void fmv_volume(uint8_t ch, uint8_t volume)
{
    fm_att[ch] = volume ? (uint8_t)(63 - volume) : 0x7F;
    atten(ch, fm_att[ch]);
}

uint8_t fmv_level(uint8_t ch)
{
    return fv_state[ch] ? (uint8_t)(fm_cur[ch] >= 63 ? 0 : 63 - fm_cur[ch]) : 0;
}

void fmv_pan(uint8_t ch, uint8_t pan)
{
    fv_pan[ch] = (uint8_t)(pan >> 6);   /* VOICE_LEFT 1, _RIGHT 2 */
    fv_rom_pan(ch, fv_pan[ch]);
}

void fmv_start(uint8_t ch, uint8_t midi, uint8_t frac, uint16_t ticks)
{
    vs_start();
    fv_state[ch] = 0;   /* the task leaves it alone meanwhile */
    fm_song[ch] = 0;
    if (fm_cur[ch] != fm_att[ch])   /* a song's note had its own volume */
        atten(ch, fm_att[ch]);
    fv_kf = (uint8_t)(frac << 2);
    fv_rom_play(ch, midi);
    SEI();
    fv_tl[ch] = (uint8_t)ticks;
    fv_th[ch] = (uint8_t)(ticks >> 8);
    fv_state[ch] = ticks ? 1 : 2;
    v_on = 1;
    CLI();
    fv_sum(ch, midi, frac);
}

void fmv_release(uint8_t ch)
{
    fv_state[ch] = 0;
    fv_rom_release(ch);
}

bool fmv_busy(uint8_t ch) { return fv_state[ch] != 0; }

/* noinline: reached through FARV (voices_quiet_far, sound.c) */
__attribute__((noinline)) void voices_quiet(void)
{
    SEI();
    sg_on = 0;   /* no song (song.c), its notes not played */
    mb_n = 0;
    sg_fade = 0;
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch) {
        fv_state[ch] = 0;
        fv_put(ch, 0x08);   /* key off */
    }
    for (uint8_t v = 0; v < VOICES; ++v)
        if (v_phase[v] || v_last[v]) {
            v_phase[v] = 0;
            v_lvl_hi[v] = v_lvl_lo[v] = 0;
            v_tk_lo[v] = v_tk_hi[v] = 0;
            v_last[v] = 0;
            vera_addr0(VRAM_PSG + v * 4u + 2, VERA_INC_0);
            VERA.data0 = 0;
        }
    CLI();
}
