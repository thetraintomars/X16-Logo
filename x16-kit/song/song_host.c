/* song_host.c — songs on a PC, for tests: song_host_tick plays a frame
   of the song (song.c's song_player_tick, song_task.S's twin), and each
   note it hands on is played at once on x16-kit/psg's and fm's host
   voices, the drum kit too, as song_events.S does on the X16 (with
   song_host_trace, the kit's drums logged). Part of x16-kit (MIT
   licence; see README.md). From X16 Logo's host/hal_host.c. Not for
   the X16. */
#if !defined(__mos__)
#include <stdio.h>

#include "fm.h"
#include "psg.h"
#include "song.h"

extern volatile uint8_t kit_sg[SONG_KIT_SLOTS], kit_ch[SONG_KIT_CHANNELS], kit_dirty,
    kit_mg[SONG_KIT_MAPS], kit_mv[SONG_KIT_MAPS], kit_mlo[SONG_KIT_MAPS],
    kit_mhi[SONG_KIT_MAPS]; /* song_kit.c */
void song_player_tick(void);  /* song.c */
void song_host_event(uint8_t v, uint8_t lo, uint8_t hi, uint8_t d);

/* song_events.S's k_*: the frames with notes counted, which frame hit
   each kit channel, the channel loaded last, the kit's last let go */
static uint8_t k_frame, kit_st[SONG_KIT_CHANNELS], k_rr, k_rel;
static uint32_t host_frames, k_seen = (uint32_t)-1;

void song_host_tick(void)
{
    ++host_frames;
    song_player_tick();
}

/* a kit note: drum g (song_events.S ekit) */
static void kit_note(uint8_t g, uint8_t d)
{
    for (uint8_t m = 0; m < SONG_KIT_MAPS; ++m)
        if (kit_mg[m] == g) { /* a voice of its own */
            song_host_event(kit_mv[m], kit_mlo[m], kit_mhi[m], d);
            return;
        }
    uint8_t s = 0;
    while (s < SONG_KIT_SLOTS && kit_sg[s] != g)
        ++s;
    if (s == SONG_KIT_SLOTS)
        return;
    int8_t c = SONG_KIT_CHANNELS - 1;
    while (c >= 0 && !((kit_pool >> c & 1) && kit_ch[c] == s))
        --c;
    if (c < 0) { /* load it onto the next channel not hit this frame */
        uint8_t x = k_rr, n = SONG_KIT_CHANNELS;
        for (;;) {
            if (++x == SONG_KIT_CHANNELS)
                x = 0;
            if ((kit_pool >> x & 1) && kit_st[x] != k_frame)
                break;
            if (--n == 0)
                return;
        }
        k_rr = x;
        c = (int8_t)x;
        kit_ch[c] = s;
        kit_dirty |= (uint8_t)(1u << c);
        fm_cur[c] = 0xFF;
        if (song_host_trace)
            printf("[voice %u loads drum %u]\n", 17 + c, g);
    }
    kit_st[c] = k_frame;
    fv_state[c] = 2;
    fm_na[c] = d;
    fm_song[c] = 1;
    fmv_host_set((uint8_t)c, d);
    if (song_host_trace)
        printf("[voice %u drum %u atten=%u]\n", 17 + c, g, fm_cur[c]);
}

/* the kit let go of (ekrel), once a frame */
static void kit_off(uint8_t d)
{
    if (k_rel == k_frame)
        return;
    k_rel = k_frame;
    for (uint8_t c = 0; c < SONG_KIT_CHANNELS; ++c)
        if (kit_ch[c] != 0xFF && fv_state[c]) {
            fv_state[c] = 0;
            if (song_host_trace)
                printf("[voice %u fm off]\n", 17 + c);
        }
    for (uint8_t m = 0; m < SONG_KIT_MAPS; ++m)
        if (kit_mg[m])
            song_host_event((uint8_t)(kit_mv[m] | 0x80), 0, 0, d);
}

/* a note of the song's (song.c post): as song_events.S's, at once; not
   in the checksum, as there */
void song_host_event(uint8_t v, uint8_t lo, uint8_t hi, uint8_t d)
{
    if (k_seen != host_frames) { /* the frame's first: as song_events.S */
        k_seen = host_frames;
        ++k_frame;
    }
    uint8_t r = v & 0x80;
    v &= 0x7F;
    if (v == SONG_KIT_V) {
        if (r)
            kit_off(d);
        else
            kit_note(lo, d);
    } else if (v >= VOICES) {
        if (r)
            fmv_host_off((uint8_t)(v - VOICES));
        else
            fmv_host_note((uint8_t)(v - VOICES), lo, hi, d);
    } else if (r) {
        psgv_host_off(v, d);
    } else {
        psgv_host_note(v, (uint16_t)(lo | hi << 8), d);
    }
}

void song_task(void) {}
void song_events(void) {}
#endif
