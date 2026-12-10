/*
 * sound.c — TONE BGTONE QUIET SOUNDP WAIT. Code bank BANK_SOUND.
 *
 * TONE pitch duration plays a square wave of pitch Hz on PSG voice 0 for
 * duration 60ths of a second and returns when it ends, as in UCBLogo
 * (where TONE is undocumented; its Mac version takes 60ths, and CSLS's
 * crypto program uses `tone 440 15`). Like UCBLogo it truncates
 * fractions and does nothing if either input is 0 or less. Pitches above
 * SND_MAX_HZ (inaudible) play as SND_MAX_HZ.
 *
 * BGTONE pitch duration queues the note and returns at once; the 60 Hz
 * interrupt plays queued notes one after another on PSG voice 1 (so
 * they never clash with TONE's voice 0) while the program runs on.
 * Pitch 0 is a rest. Up to 15 notes wait in the queue; when it is full,
 * BGTONE waits for room. QUIET empties the queue and silences it, as
 * does the STOP key; SOUNDP is TRUE until the last queued note ends.
 * These are ours: UCBLogo has only the blocking TONE.
 *
 * TONE and WAIT wait a tick at a time and check the STOP key at each, so a long
 * WAIT or TONE can be stopped; TONE turns its voice off first.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank11.text" rodata = ".bank11.rodata"
#endif

#include "core/error.h"
#include "core/number.h"
#include "hal/hal.h"
#include "prims/prims.h"

#define TONE_VOICE  0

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

/* t ticks (1/60 s), checking the STOP key each tick; true if stopped */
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

obj p_wait(void)
{
    int32_t t = arg_int(0);
    if (t < 0)
        err_bad_input(pargs[0]);
    if (wait_ticks(t))
        err_stopped();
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

obj p_soundp(void) { return truth_obj(snd_bg_busy()); }
