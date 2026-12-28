/* song_kit.c — the drum kit's C side (song.h): the ROM's FM drums the
   stored patterns use, copied into slots for song_events.S to load onto
   the kit's FM channels; the drums given voices of their own; and a
   channel the kit borrowed given back its instrument. SONG_KIT_BANK on
   the X16 if defined (song_place.h), with x16-kit/fm's voices; the same
   on a PC, without the ROM. Part of x16-kit (MIT licence; see
   README.md). From X16 Logo's x16/voices.c and prims/voices.c. */
#include "song_place.h"
#if defined(__mos__) && defined(SONG_KIT_BANK)
SONG_PLACE(SONG_KIT_BANK)
#define KDATA SONG_DATA(SONG_KIT_BANK, song_kit)
#else
#define KDATA
#endif

#include "fm.h"
#include "song.h"

#if defined(__mos__)
#define KIT_SEI() __asm__ volatile("sei" ::: "memory")
#define KIT_CLI() __asm__ volatile("cli" ::: "memory")
#else
#include <stdio.h>
#define KIT_SEI() ((void)0)
#define KIT_CLI() ((void)0)
bool song_host_trace;
#endif

/* kit_sg: each slot's drum (0: free); kit_ch: the slot loaded on each of
   FM channels 0-5 ($FF: none); kit_dirty: bit c, channel c has a drum
   the ROM's copy of the chip doesn't know about; kit_m*: up to
   SONG_KIT_MAPS drums (kit_mg, 0: free) played on voice kit_mv (0-23)
   as a note of kit_mlo, kit_mhi. song_events.S reads them all. */
KDATA volatile uint8_t kit_sg[SONG_KIT_SLOTS] = {0},
                       kit_ch[SONG_KIT_CHANNELS] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
                       kit_dirty = 0, kit_mg[SONG_KIT_MAPS] = {0}, kit_mv[SONG_KIT_MAPS] = {0},
                       kit_mlo[SONG_KIT_MAPS] = {0}, kit_mhi[SONG_KIT_MAPS] = {0};

#if defined(__mos__)
/* each slot's drum as the ROM's ym_setdrum leaves a channel: its
   registers in kit_reg's order, KIT_REC bytes */
#define KIT_REC 28
KDATA uint8_t kit_data[SONG_KIT_SLOTS * KIT_REC] = {0};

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

/* drum g into slot s: through channel 7 (put back as it was after) */
static void kit_copy(uint8_t s, uint8_t g)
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
#else
static void kit_copy(uint8_t s, uint8_t g)
{
    if (song_host_trace)
        printf("[kit copies drum %u into slot %u]\n", g, s);
}
#endif

/* noinline: x16-kit/fm calls it through FMV_CLAIM from several places */
__attribute__((noinline)) void song_kit_back(uint8_t ch)
{
    uint8_t bit = (uint8_t)(1u << ch);
    if (ch >= SONG_KIT_CHANNELS || !(kit_dirty & bit))
        return;
    KIT_SEI();
    kit_dirty = (uint8_t)(kit_dirty & ~bit);
    kit_ch[ch] = 0xFF;
    KIT_CLI();
#if defined(__mos__)
    /* the ROM's copy of its registers (the instrument it should have)
       back into the chip */
    for (uint8_t i = 0; i < KIT_REC; ++i) {
        uint8_t r = (uint8_t)(kit_reg(i) + ch);
        fv_rom_write(fv_rom_read(r), r);
    }
    fmv_read_levels(ch);
#else
    if (song_host_trace)
        printf("[voice %u instrument back]\n", 17 + ch);
#endif
    fm_cur[ch] = fm_att[ch];
}

/* A channel with a kit's drum keeps the drum's levels if it is still
   the kit's (kit_pool), else gets its instrument back; the others'
   levels are read again, as the program may have loaded instruments
   without fmv_instrument (Logo's PLAY and BGPLAY). noinline: called
   from another bank's code, through a FAR wrapper */
__attribute__((noinline)) void song_levels(void)
{
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch) {
        uint8_t bit = (uint8_t)(1u << ch);
        if (ch < SONG_KIT_CHANNELS && (kit_dirty & bit)) {
            if (!(kit_pool & bit))
                song_kit_back(ch);
        } else {
            fmv_read_levels(ch);
        }
    }
}

static bool needed(uint8_t g)
{
    g = (uint8_t)(g - 25);
    return kit_need[g >> 3] & (1u << (g & 7));
}

/* the slot drum g is copied into, or SONG_KIT_SLOTS */
static uint8_t slot_of(uint8_t g)
{
    uint8_t s = 0;
    while (s < SONG_KIT_SLOTS && kit_sg[s] != g)
        ++s;
    return s;
}

__attribute__((noinline)) bool song_drums(void)
{
    for (uint8_t g = 25; g <= 87; ++g) {
        if (!needed(g) || slot_of(g) < SONG_KIT_SLOTS)
            continue; /* not used, or copied already */
        uint8_t s = slot_of(0); /* a free slot, or one no pattern uses now */
        for (uint8_t t = 0; s == SONG_KIT_SLOTS && t < SONG_KIT_SLOTS; ++t)
            if (!needed(kit_sg[t]))
                s = t;
        if (s == SONG_KIT_SLOTS)
            return false;
        KIT_SEI();
        kit_sg[s] = 0; /* the task leaves it alone meanwhile */
        for (uint8_t c = 0; c < SONG_KIT_CHANNELS; ++c)
            if (kit_ch[c] == s)
                kit_ch[c] = 0xFF;
        KIT_CLI();
        kit_copy(s, g);
        kit_sg[s] = g;
    }
    return true;
}

__attribute__((noinline)) bool song_drum_map(uint8_t g, uint8_t v, uint8_t lo, uint8_t hi)
{
    uint8_t m = 0; /* its entry, or a free one */
    while (m < SONG_KIT_MAPS && kit_mg[m] != g)
        ++m;
    if (m == SONG_KIT_MAPS && v != SONG_NONE)
        for (m = 0; m < SONG_KIT_MAPS && kit_mg[m]; ++m)
            ;
    if (m == SONG_KIT_MAPS)
        return v == SONG_NONE; /* the ROM's already; or no room */
    KIT_SEI();
    kit_mg[m] = v == SONG_NONE ? 0 : g;
    kit_mv[m] = v;
    kit_mlo[m] = lo;
    kit_mhi[m] = hi;
    KIT_CLI();
    return true;
}
