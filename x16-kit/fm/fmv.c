/* fmv.c — the FM voices' C side, on the X16: FMV_BANK if defined
   (fm_place.h). Part of x16-kit (MIT licence; see README.md). From X16
   Logo's x16/voices.c.

   The YM2151's channels, set up and started through the ROM's audio
   bank (fmv_rom.S); fmv_task (fmv_task.S) counts each timed note down
   and lets it go. */
#include "fm_place.h"
#if defined(__mos__)
#if defined(FMV_BANK)
FM_PLACE(FMV_BANK)
#define FDATA FM_DATA(FMV_BANK)
#else
#define FDATA
#endif

#include "fm.h"
#include "vsync.h"

#define FM_SEI() __asm__ volatile("sei" ::: "memory")
#define FM_CLI() __asm__ volatile("cli" ::: "memory")

void fv_rom_play(uint8_t ch, uint8_t midi); /* fmv_rom.S */
void fv_rom_patch(uint8_t ch, uint8_t patch);
void fv_rom_own(uint8_t ch);
void fv_rom_atten(uint8_t ch, uint8_t atten);
void fv_rom_pan(uint8_t ch, uint8_t pan);
void fv_rom_release(uint8_t ch);

/* state 0 free, 1 timed (tl/th ticks left), 2 held. kf: the next
   note's KF register, for fmv_rom.S. */
FDATA volatile uint8_t fv_state[FM_VOICES] = {0}, fv_tl[FM_VOICES] = {0}, fv_th[FM_VOICES] = {0};
FDATA uint8_t fv_kf = 0;

/* levels for fmv_ev_note's notes, which fmv_task.S writes to the chip
   itself (the interrupt can't call the ROM): base, the four operators'
   TL registers as the instrument has them (M1 M2 C1 C2, from the ROM's
   copy, which leaves the volume out); car, which of the four are
   carriers (bit k), the ones a volume changes; att, fmv_volume's
   attenuation (0 loud .. $7F silent); cur, the attenuation the carriers
   have in the chip now. song: $80 while the note is fmv_ev_note's,
   which FMV_FADE makes quieter; na, that note's own attenuation. */
FDATA volatile uint8_t fm_base[FM_VOICES * 4] = {0}, fm_car[FM_VOICES] = {0},
                       fm_att[FM_VOICES] = {0}, fm_cur[FM_VOICES] = {0}, fm_song[FM_VOICES] = {0},
                       fm_na[FM_VOICES] = {0};
/* pan: ym_setpan's 1-3, put back after an instrument is loaded (a patch
   has its own) */
FDATA uint8_t fv_pan[FM_VOICES] = {3, 3, 3, 3, 3, 3, 3, 3};
#if defined(FMV_FADE_OWN)
FDATA volatile uint8_t fmv_fade = 0;
#endif

/* the program's own instrument: here in FMV_BANK, which is mapped when
   the ROM reads it (ym_loadpatch reads from the RAM bank it was called
   with) */
FDATA uint8_t fmv_own[FM_PATCH_BYTES] = {0};

#if defined(FM_CHECKSUM)
void snd_sum_byte(uint8_t b); /* x16-kit/psg, resident */
/* a note: the voice (numbered after the PSG's 16), then its key code
   and fraction registers as the ROM wrote them (its copy: the chip
   can't be read back) */
static void fv_sum(uint8_t ch)
{
    snd_sum_byte((uint8_t)(16 + ch));
    snd_sum_byte(fv_rom_read((uint8_t)(0x28 + ch)));
    snd_sum_byte(fv_rom_read((uint8_t)(0x30 + ch)));
}
#else
#define fv_sum(ch) ((void)0)
#endif

/* channel ch's levels (fm_base, fm_car) from the ROM's copy of the
   chip: the carriers by the connection, the low 3 bits of $20+ch.
   noinline: a program may call it from another bank's code through a
   FAR wrapper. */
__attribute__((noinline)) void fmv_read_levels(uint8_t ch)
{
    static const uint8_t carriers[8] = {8, 8, 8, 8, 12, 14, 14, 15};
    uint8_t car = carriers[fv_rom_read((uint8_t)(0x20 + ch)) & 7];
    uint8_t b[4];
    for (uint8_t k = 0; k < 4; ++k)
        b[k] = fv_rom_read((uint8_t)(0x60 + k * 8 + ch)) & 0x7F;
    FM_SEI();
    for (uint8_t k = 0; k < 4; ++k)
        fm_base[ch * 4 + k] = b[k];
    fm_car[ch] = car;
    FM_CLI();
}

/* after an instrument is loaded: the voice's pan, volume and wobble,
   not the instrument's */
static void loaded(uint8_t ch)
{
    fv_rom_pan(ch, fv_pan[ch]);
    fm_cur[ch] = fm_att[ch];
    fmv_read_levels(ch);
#if !defined(FMV_NO_LFO)
    fmv_lfo(FMV_PUT, ch, 0);
#endif
}

void fmv_instrument(uint8_t ch, uint8_t patch)
{
    FMV_CLAIM(ch);
    fv_rom_patch(ch, patch); /* the ROM adds its attenuation, fm_att */
    loaded(ch);
}

void fmv_own_load(uint8_t ch)
{
    FMV_CLAIM(ch);
    fv_rom_own(ch);
    loaded(ch);
}

/* the ROM writes the carriers with attenuation a */
static void atten(uint8_t ch, uint8_t a)
{
    fv_rom_atten(ch, a);
    fm_cur[ch] = a;
}

void fmv_volume(uint8_t ch, uint8_t volume)
{
    FMV_CLAIM(ch);
    fm_att[ch] = volume ? (uint8_t)(63 - volume) : 0x7F;
    atten(ch, fm_att[ch]);
}

uint8_t fmv_level(uint8_t ch)
{
    return fv_state[ch] ? (uint8_t)(fm_cur[ch] >= 63 ? 0 : 63 - fm_cur[ch]) : 0;
}

void fmv_pan(uint8_t ch, uint8_t pan)
{
    FMV_CLAIM(ch);
    fv_pan[ch] = (uint8_t)(pan >> 6); /* VOICE_LEFT 1, _RIGHT 2 */
    fv_rom_pan(ch, fv_pan[ch]);
}

void fmv_start(uint8_t ch, uint8_t midi, uint8_t frac, uint16_t ticks)
{
    FMV_ON_START();
    FMV_CLAIM(ch);
    fv_state[ch] = 0; /* the task leaves it alone meanwhile */
    fm_song[ch] = 0;
    if (fm_cur[ch] != fm_att[ch]) /* a sequencer's note had its own volume */
        atten(ch, fm_att[ch]);
    fv_kf = (uint8_t)(frac << 2);
    fv_rom_play(ch, midi);
    FM_SEI();
    fv_tl[ch] = (uint8_t)ticks;
    fv_th[ch] = (uint8_t)(ticks >> 8);
    fv_state[ch] = ticks ? 1 : 2;
    FM_CLI();
    fv_sum(ch);
}

void fmv_release(uint8_t ch)
{
    fv_state[ch] = 0;
    fv_rom_release(ch);
}

bool fmv_busy(uint8_t ch) { return fv_state[ch] != 0; }

/* noinline: a program may reach these through a FAR wrapper */
__attribute__((noinline)) bool fmv_any(void)
{
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch)
        if (fv_state[ch])
            return true;
    return false;
}

__attribute__((noinline)) void fmv_quiet(void)
{
    FM_SEI();
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch) {
        fv_state[ch] = 0;
        fv_put(ch, 0x08); /* key off */
    }
    FM_CLI();
}
#endif
