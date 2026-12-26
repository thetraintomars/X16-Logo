/*
 * drums.c — the drum kit's names (2026-12-23), for PATTERN's kit track
 * (prims/song.c) and SETDRUM (prims/voices.c). Code bank BANK_DRUMS
 * (24), through drum_of (far.c). Ours: UCBLogo has no music.
 *
 * A drum is a General MIDI percussion note, 25-87, the numbers the X16
 * ROM's drum kit (ym_setdrum) and any MIDI drum machine use. The common
 * ones have names; every one is also drumNN (drum36 is the kick).
 *
 * Also the sound engine's pitches (pitch.inc), for NOTE, SETDRUM (bank
 * 22) and PATTERN (bank 23), through pitch_far (far.c): one copy here,
 * where there is room, not one in each of those banks.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank24.text" rodata = ".bank24.rodata"
#endif

#include "core/bank.h"
#include "core/divide.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "prims/song.h"

#if defined(HAL_X16)
#define PITCH_DATA __attribute__((section(".bank24.data.pitch")))
#define PITCH_CONST __attribute__((section(".bank24.rodata.pitch")))
#else
#define PITCH_DATA
#define PITCH_CONST
#endif
#include "prims/pitch.inc"

/* x as a pitch (song.h PITCH_*): checked; a PSG frequency word; an FM
   voice's MIDI note, then its fraction (64ths); or the FM key code,
   then the key fraction register + 1, as a pattern's FM step */
BANKED_ENTRY uint16_t pitch_impl(obj x, uint8_t kind)
{
    pitch_of(x);
    if (kind == PITCH_CHECK)
        return 0;
    if (kind == PITCH_PSG)
        return psg_word();
    uint8_t m = fm_note(x);
    if (kind == PITCH_FM)
        return (uint16_t)(m | pt_frac << 8);
    /* the YM2151's key code: octave, then the note's code from C# (C
       is code 14 of the octave below) */
    static PITCH_CONST const uint8_t code[12] = {14, 0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13};
    uint8_t o = (uint8_t)pt_o;
    uint8_t kc = pt_s ? (uint8_t)(o << 4 | code[pt_s]) : (uint8_t)((o - 1) << 4 | 14);
    return (uint16_t)(kc | (pt_frac << 2 | 1) << 8);   /* never 0: not a rest */
}

/* the names, each ended by a 0, and their General MIDI numbers */
static const char names[] =
    "kick\0snare\0rim\0clap\0hat\0pedalhat\0openhat\0crash\0ride\0splash\0"
    "tom1\0tom2\0tom3\0tom4\0tom5\0tom6\0cowbell\0tambourine\0shaker\0"
    "bongo\0conga\0woodblock\0claves\0triangle\0";
static const uint8_t gm[] = {36, 38, 37, 39, 42, 44, 46, 49, 51, 55, 50, 48,
                             47, 45, 43, 41, 56, 54, 82, 60, 63, 76, 75, 81};

/* x's drum, 25-87, or 0 if it isn't one: a name above, or drumNN;
   DRUM_KIT for the word kit (PATTERN's kit track, MUTE "kit) */
static uint8_t drum(obj x)
{
    if (!is_word(x))
        return 0;
    uint8_t n = obj_text(x, txt_b);
    for (uint8_t k = 0; k < n; ++k)
        if (txt_b[k] >= 'A' && txt_b[k] <= 'Z')
            txt_b[k] = (char)(txt_b[k] + 32);
    if (n == 3 && txt_b[0] == 'k' && txt_b[1] == 'i' && txt_b[2] == 't')
        return DRUM_KIT;
    if (n == 6 && txt_b[0] == 'd' && txt_b[1] == 'r' && txt_b[2] == 'u'
        && txt_b[3] == 'm' && txt_b[4] >= '0' && txt_b[4] <= '9'
        && txt_b[5] >= '0' && txt_b[5] <= '9') {
        uint8_t g = (uint8_t)((txt_b[4] - '0') * 10 + txt_b[5] - '0');
        return g >= 25 && g <= 87 ? g : 0;
    }
    const char *p = names;
    for (uint8_t i = 0; i < sizeof gm; ++i) {
        uint8_t k = 0;
        while (k < n && p[k] == txt_b[k])
            ++k;
        if (k == n && p[k] == 0)
            return gm[i];
        while (*p++)
            ;
    }
    return 0;
}

BANKED_ENTRY uint8_t drum_of_impl(obj x) { return drum(x); }

/* a step of a kit track, x: its drums in txt_a[0..], the count (0: a
   - or a .); then, in the high byte, a volume's 64 - volume (0: none).
   A drum's name, or a list of names, maybe then a volume */
BANKED_ENTRY uint16_t kit_step_impl(obj x)
{
    if (is_word(x) && !num_is_number_obj(x)) {
        uint8_t n = obj_text(x, txt_b);
        if (n == 1 && (txt_b[0] == '-' || txt_b[0] == '.'))
            return 0;
    }
    uint8_t h = 0, d = 0;
    for (obj l = is_list(x) ? x : cons(x, NIL); l != NIL; l = cdr(l)) {
        obj e = car(l);
        uint8_t g = drum(e);
        if (g == DRUM_KIT)
            g = 0;
        if (!g && cdr(l) == NIL && h && is_list(x)) {   /* its volume */
            num nv;
            int32_t v;
            if (!num_of(e, &nv) || !num_to_int(&nv, &v) || v < 0 || v > 63)
                err_bad_input(e);
            d = (uint8_t)(64 - v);
            break;
        }
        if (!g || h == 8)
            err_bad_input(x);
        txt_a[h++] = (char)g;
    }
    if (!h)
        err_bad_input(x);
    return (uint16_t)(h | d << 8);
}
