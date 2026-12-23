/*
 * sound.c — TONE BGTONE QUIET SOUNDP PLAY INSTRUMENT WAIT. Code bank
 * BANK_SOUND.
 *
 * TONE pitch duration plays a square wave of pitch Hz on PSG voice 16 for
 * duration 60ths of a second and returns when it ends, as in UCBLogo
 * (where TONE is undocumented; its Mac version takes 60ths, and CSLS's
 * crypto program uses `tone 440 15`). Like UCBLogo it truncates
 * fractions and does nothing if either input is 0 or less. Pitches above
 * SND_MAX_HZ (inaudible) play as SND_MAX_HZ.
 *
 * BGTONE pitch duration queues the note and returns at once; the 60 Hz
 * interrupt plays queued notes one after another on PSG voice 15 (so
 * they never clash with TONE's voice 16) while the program runs on. (Both
 * moved to the top in 2026-12-23, leaving 1-14 for NOTE: voices.c.)
 * Pitch 0 is a rest. Up to 15 notes wait in the queue; when it is full,
 * BGTONE waits for room. QUIET empties the queue and silences it, as
 * does the STOP key; SOUNDP is TRUE until the last queued note ends.
 * These are ours: UCBLogo has only the blocking TONE.
 *
 * PLAY notes plays a tune on the YM2151 (FM_CHANNEL, voice 24) and returns when
 * it ends: notes is a word, or a list of words joined with spaces, in
 * X16 BASIC's FMPLAY notation (e.g. [t120 o4 l8 c d e f g2 r4 >c],
 * see the X16 Programmer's Reference Guide), played by the ROM's own
 * player. Letters are made capitals for it. Up to 255 characters.
 * INSTRUMENT n loads ROM instrument n (0-162, as BASIC's FMINST) for
 * PLAY and BGPLAY. Both are ours (UCBLogo has no FM).
 *
 * BGPLAY notes is PLAY in the background, as BGTONE is TONE: the notes
 * are worked out here and queued (hal.h fm_bg_add), and the 60 Hz
 * interrupt plays them on FM_BG_CHANNEL (voice 23) while the program runs on. Up to
 * 127 notes wait; when the queue is full BGPLAY waits for room. QUIET
 * and STOP empty it, SOUNDP is TRUE while it plays. It reads the same
 * notation as PLAY: notes A-G with + (sharp) or - (flat), a length
 * (1 whole ... 64) and dots, R rests, O octave 0-7, < and >, L default
 * length, T tempo (quarter notes a minute); anything else is skipped.
 * Tempo, octave and length carry on from one BGPLAY to the next. Middle
 * C is O4 C, as in PLAY. Without an INSTRUMENT first it uses 0 (piano).
 *
 * TONE and WAIT wait a tick at a time and check the STOP key at each, so a long
 * WAIT or TONE can be stopped; TONE turns its voice off first.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank11.text" rodata = ".bank11.rodata"
#endif

#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "hal/hal.h"
#include "prims/prims.h"

#define TONE_VOICE  15   /* Logo voice 16 (it was 1 until 2026-12-23) */

/* input i as a whole number, fractions dropped (UCBLogo's TONE) */
static int32_t arg_trunc(uint8_t i)
{
    num n;
    if (!num_of(pargs[i], &n))
        err_bad_input(pargs[i]);
    if (!n.isf)
        return n.i;
    if (n.f >= 2147483520.0f)   /* largest float below 2^31 */
        return INT32_MAX;
    if (n.f <= -2147483648.0f)
        return INT32_MIN;
    return (int32_t)n.f;
}

/* ticks since `from` (a hal_ticks value), across the clock's wrap */
static uint32_t ticks_since(uint32_t from)
{
    uint32_t now = hal_ticks();
    return now >= from ? now - from : now + HAL_TICKS_WRAP - from;
}

/* t ticks (1/60 s), checking the STOP key each tick; true if stopped.
   (TONE. WAIT is the machine's: core/eval.c K_WAIT.) */
static bool wait_ticks(int32_t t)
{
    while (t-- > 0) {
        hal_wait_ticks(1);
        if (hal_stop_key())
            return true;
    }
    return false;
}

obj p_tone(void)
{
    int32_t hz = arg_trunc(0);
    int32_t ticks = arg_trunc(1);
    if (hz <= 0 || ticks <= 0)
        return NOVALUE;
    if (hz > SND_MAX_HZ)
        hz = SND_MAX_HZ;
    snd_tone(TONE_VOICE, (uint16_t)hz, SND_VOLUME);
    bool stopped = wait_ticks(ticks);
    snd_off(TONE_VOICE);
    if (stopped)
        err_stopped();
    return NOVALUE;
}

/* TIMER: seconds since start-up or RESETTIMER, to 1/60 s (Scratch's
   and NetLogo's unit; MicroWorlds counts tenths). RESETTIMER / RESETT
   starts it again from 0. (Step 9) */
static uint32_t timer_base;

obj p_timer(void)
{
    uint32_t t = ticks_since(timer_base);
    if (t % 60 == 0)
        return num_from_i32((int32_t)(t / 60));
    return num_from_float((float)t / 60.0f);
}

obj p_resettimer(void)
{
    timer_base = hal_ticks();
    return NOVALUE;
}

obj p_bgtone(void)
{
    int32_t hz = arg_int(0);
    int32_t ticks = arg_int(1);
    if (hz < 0 || hz > SND_MAX_HZ)
        err_bad_input(pargs[0]);
    if (ticks < 0 || ticks > 65535)
        err_bad_input(pargs[1]);
    if (ticks == 0)
        return NOVALUE;
    while (!snd_bg_add((uint16_t)hz, (uint16_t)ticks))
        if (wait_ticks(1))   /* queue full: wait for room */
            err_stopped();
    return NOVALUE;
}

obj p_quiet(void)
{
    snd_quiet();
    return NOVALUE;
}

obj p_soundp(void) { return truth_obj(snd_bg_busy() || fm_bg_busy()); }

#if defined(HAL_X16)
__attribute__((section(".bank11.data.bgplay")))
#endif
static uint8_t bg_patched = 0;   /* 1 once PLAY's and BGPLAY's channels have one */

/* PLAY and BGPLAY start on the piano (the ROM gives each FM channel a
   different instrument, and theirs are the last two), until INSTRUMENT */
static void play_patched(void)
{
    if (!bg_patched) {
        fm_patch_load(0);
        fm_bg_patch(0);
        bg_patched = 1;
    }
}

/* add word w's text to PLAY's string at len, in capitals; the new length */
static uint16_t play_add(char *buf, uint16_t len, obj w)
{
    if (!is_wordlike(w))
        err_bad_input(pargs[0]);
    uint8_t n = obj_text(w, buf + len);
    for (uint8_t i = 0; i < n; ++i) {
        char c = buf[len + i];
        if (c >= 'a' && c <= 'z')
            buf[len + i] = (char)(c - 'a' + 'A');
    }
    return len + n;
}

/* PLAY's and BGPLAY's input as text in fm_text, in capitals; its length */
static uint16_t play_text(void)
{
    char *buf = fm_text();
    uint16_t len = 0;
    obj x = pargs[0];
    if (is_list(x)) {
        for (; x != NIL; x = cdr(x)) {
            if (len) {
                if (len >= FM_TEXT_MAX)   /* no room for a space and more */
                    err_bad_input(pargs[0]);
                buf[len++] = ' ';
            }
            /* len <= FM_TEXT_MAX here, so the word (up to 255 characters
               and a NUL) fits in fm_text's FM_TEXT_MAX + 256 bytes */
            len = play_add(buf, len, car(x));
            if (len > FM_TEXT_MAX)
                err_bad_input(pargs[0]);   /* too long */
        }
    } else {
        len = play_add(buf, 0, x);
    }
    if (len > FM_TEXT_MAX)
        err_bad_input(pargs[0]);
    return len;
}

obj p_play(void)
{
    uint16_t len = play_text();
    if (len == 0)
        return NOVALUE;
    play_patched();
    fm_play((uint8_t)len);
    if (hal_stop_key()) {   /* the ROM player stops early on STOP too */
        fm_stop();
        err_stopped();
    }
    return NOVALUE;
}

obj p_instrument(void)
{
    int32_t n = arg_int(0);
    if (n < 0 || n >= FM_PATCHES)
        err_bad_input(pargs[0]);
    fm_patch_load((uint8_t)n);
    fm_bg_patch((uint8_t)n);
    bg_patched = 1;
    return NOVALUE;
}

/* BGPLAY's settings, kept from one BGPLAY to the next (in this bank:
   resident RAM is short) */
#if defined(HAL_X16)
#define BANKDATA __attribute__((section(".bank11.data.bgplay")))
#else
#define BANKDATA
#endif
static BANKDATA uint8_t bp_oct = 4, bp_len = 4, bp_tempo = 120;

/* the number at text[*i] (digits), or -1 if there is none */
static int16_t bp_num(const char *t, uint16_t *i, uint16_t len)
{
    int16_t n = -1;
    while (*i < len && t[*i] >= '0' && t[*i] <= '9') {
        n = (int16_t)((n < 0 ? 0 : n) * 10 + (t[*i] - '0'));
        if (n > 999)
            n = 999;
        ++*i;
    }
    return n;
}

obj p_bgplay(void)
{
    /* semitones above C for A..G; YM2151 note codes for C#..B (C is
       code 14 of the octave below) */
    static const uint8_t semi[7] = {9, 11, 0, 2, 4, 5, 7};
    static const uint8_t code[12] = {14, 0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13};
    uint16_t len = play_text();
    const char *t = fm_text();
    play_patched();
    for (uint16_t i = 0; i < len;) {
        char c = t[i++];
        int16_t n;
        if ((c >= 'A' && c <= 'G') || c == 'R') {
            int16_t s = c == 'R' ? 0 : semi[c - 'A'];
            while (i < len && (t[i] == '+' || t[i] == '-'))
                s += t[i++] == '+' ? 1 : -1;
            n = bp_num(t, &i, len);
            uint8_t l = n >= 1 && n <= 64 ? (uint8_t)n : bp_len;
            /* length in half ticks: a whole note is 4 quarters of
               3600/tempo ticks; each dot adds half of what it adds last */
            uint16_t half = 28800u / (uint16_t)(bp_tempo * l);   /* <= 28800 */
            uint16_t h2 = half;
            while (i < len && t[i] == '.') {
                half /= 2;
                h2 += half;   /* < 2 * 28800 */
                ++i;
            }
            uint16_t ticks = (uint16_t)((h2 + 1) / 2);
            if (ticks == 0)
                ticks = 1;
            uint8_t kc = FM_REST;
            if (c != 'R') {
                /* octave and semitone without dividing (a divide pulls a
                   runtime routine into resident RAM): the letter's
                   semitone plus sharps and flats, folded once each way */
                int8_t o = (int8_t)bp_oct;
                if (s >= 12) {
                    s -= 12;
                    ++o;
                }
                if (s < 0) {
                    s += 12;
                    --o;
                }
                if (s < 0 || s > 11)
                    s = s < 0 ? 0 : 11;   /* a dozen sharps: give up */
                if (o > 7) {
                    o = 7;
                    s = 11;
                }
                if (o < 0 || (o == 0 && s == 0)) {
                    o = 0;
                    s = 1;   /* C0 has no key code: C#0 */
                }
                kc = s ? (uint8_t)(o << 4 | code[s]) : (uint8_t)((o - 1) << 4 | 14);
            }
            while (!fm_bg_add(kc, ticks))
                if (wait_ticks(1))   /* queue full: wait for room */
                    err_stopped();
        } else if (c == 'O') {
            n = bp_num(t, &i, len);
            if (n >= 0 && n <= 7)
                bp_oct = (uint8_t)n;
        } else if (c == 'L') {
            n = bp_num(t, &i, len);
            if (n >= 1 && n <= 64)
                bp_len = (uint8_t)n;
        } else if (c == 'T') {
            n = bp_num(t, &i, len);
            if (n >= 1 && n <= 255)
                bp_tempo = (uint8_t)n;
        } else if (c == '>') {
            if (bp_oct < 7)
                ++bp_oct;
        } else if (c == '<') {
            if (bp_oct > 0)
                --bp_oct;
        }
    }
    return NOVALUE;
}
