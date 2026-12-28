/* psg_voices.c — the PSG voices' C side, on the X16: PSGV_BANK if
   defined (psg_place.h). Part of x16-kit (MIT licence; see README.md).
   From X16 Logo's x16/voices.c.

   Each voice's state is in byte arrays here (in PSGV_BANK too), which
   psg_vtask.S's psgv_task steps once a frame. C sets a note up with
   interrupts off and the task does the rest: the envelope, the note's
   length, and the volume register. The frequency and wave registers
   are written here when a note starts or the wave changes. */
#include "psg_place.h"
#if defined(__mos__)
#if defined(PSGV_BANK)
PSG_PLACE(PSGV_BANK)
#define VDATA PSG_DATA(PSGV_BANK)
#else
#define VDATA
#endif

#include "psg.h"
#include "vsync.h"

#include "psg_int.h"

#if defined(PSG_CHECKSUM)
void PSGV_SUM_REGS(uint8_t voice, uint8_t first, uint8_t n);
#define v_sum_regs PSGV_SUM_REGS
#else
#define v_sum_regs(voice, first, n) ((void)0)
#endif
extern volatile uint8_t PSGV_FADE;

/* The state psgv_task reads (psg_vtask.S names them too). phase: 0
   free, 1 attack, 2 decay, 3 sustain, 4 release. level: volume * 256.
   tk: ticks the note has left (0: held). last: the volume register as
   last written (V_REWRITE: write it next frame; $01 is never written,
   as a voice that sounds has a speaker bit set). song: $80 while the
   note is psgv_ev_note's, which PSGV_FADE makes quieter. */
VDATA volatile uint8_t v_phase[VOICES] = {0}, v_lvl_lo[VOICES] = {0}, v_lvl_hi[VOICES] = {0},
                       v_peak[VOICES] = {0}, v_sus[VOICES] = {0}, v_ar_lo[VOICES] = {0},
                       v_ar_hi[VOICES] = {0}, v_dr_lo[VOICES] = {0}, v_dr_hi[VOICES] = {0},
                       v_rr_lo[VOICES] = {0}, v_rr_hi[VOICES] = {0}, v_tk_lo[VOICES] = {0},
                       v_tk_hi[VOICES] = {0}, v_last[VOICES] = {0}, v_song[VOICES] = {0};
#define V16(x) {x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x}
VDATA volatile uint8_t v_pan[VOICES] = V16(PSG_LR);
VDATA uint8_t v_wave[VOICES] = V16(0x3F);
VDATA volatile uint8_t v_on = 0; /* 1 once a note has been started */
#if defined(PSGV_FADE_OWN)
VDATA volatile uint8_t psgv_fade = 0;
#endif

/* each voice's envelope for its next note (voice_shape), which
   voice_start and psgv_ev_note copy */
VDATA uint8_t t_peak[VOICES] = V16(63), t_sus[VOICES] = V16(63), t_ar_lo[VOICES] = {0},
              t_ar_hi[VOICES] = V16(VOICE_NOW >> 8), t_dr_lo[VOICES] = {0},
              t_dr_hi[VOICES] = V16(VOICE_NOW >> 8), t_rr_lo[VOICES] = {0},
              t_rr_hi[VOICES] = V16(VOICE_NOW >> 8);

static void put_wave(uint8_t v)
{
    psg_at(VRAM_PSG + v * 4u + 3, VERA_INC_0);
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
    PSG_SEI();
    v_pan[v] = pan;
    v_last[v] = V_REWRITE; /* the task writes the new speakers */
    PSG_CLI();
}

void voice_shape(uint8_t v, uint8_t peak, uint8_t sustain, uint16_t attack, uint16_t decay,
                 uint16_t release)
{
    PSG_SEI(); /* a sequencer may start a note with it meanwhile */
    t_peak[v] = peak;
    t_sus[v] = sustain;
    t_ar_lo[v] = (uint8_t)attack;
    t_ar_hi[v] = (uint8_t)(attack >> 8);
    t_dr_lo[v] = (uint8_t)decay;
    t_dr_hi[v] = (uint8_t)(decay >> 8);
    t_rr_lo[v] = (uint8_t)release;
    t_rr_hi[v] = (uint8_t)(release >> 8);
    PSG_CLI();
}

void voice_start(uint8_t v, uint16_t freq, uint16_t ticks)
{
    PSGV_ON_START();
    PSG_SEI();
    psg_at(VRAM_PSG + v * 4u, VERA_INC_1);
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
    v_song[v] = 0; /* the program's, not a sequencer's */
    v_on = 1;
    PSG_CLI();
    v_sum_regs(v, 0, 2);
    put_wave(v);
}

void voice_release(uint8_t v)
{
    PSG_SEI();
    if (v_phase[v] && v_phase[v] < 4) {
        v_tk_lo[v] = v_tk_hi[v] = 0;
        v_phase[v] = 4;
    }
    PSG_CLI();
}

bool voice_busy(uint8_t v) { return v_phase[v] != 0; }

uint8_t voice_level(uint8_t v)
{
    uint8_t l = v_phase[v] ? v_lvl_hi[v] : 0;
    if (v_song[v]) /* less the fade, as psgv_task writes it */
        l = l > PSGV_FADE ? (uint8_t)(l - PSGV_FADE) : 0;
    return l;
}

/* noinline: a program may reach these through a FAR wrapper */
__attribute__((noinline)) bool psgv_any(void)
{
    for (uint8_t v = 0; v < VOICES; ++v)
        if (v_phase[v])
            return true;
    return false;
}

__attribute__((noinline)) void psgv_quiet(void)
{
    PSG_SEI();
    for (uint8_t v = 0; v < VOICES; ++v)
        if (v_phase[v] || v_last[v]) {
            v_phase[v] = 0;
            v_lvl_hi[v] = v_lvl_lo[v] = 0;
            v_tk_lo[v] = v_tk_hi[v] = 0;
            v_last[v] = 0;
            psg_at(VRAM_PSG + v * 4u + 2, VERA_INC_0);
            VERA.data0 = 0;
        }
    PSG_CLI();
}
#endif
