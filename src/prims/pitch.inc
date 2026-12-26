/* pitch.inc — pitches for the sound engine, included by prims/drums.c
 * (bank 24), whose pitch_impl NOTE, SETDRUM (bank 22) and PATTERN (bank
 * 23) reach through pitch_far (far.c); until the drum kit (2026-12-23)
 * banks 22 and 23 each had a copy. The includer defines
 * PITCH_DATA: the section for the state below (a code bank's data, not
 * resident RAM), and PITCH_CONST: the section for its tables, in the
 * includer's bank. The tables need a section named: LTO merges equal
 * constants, and without one song.c's copy was folded into voices.c's,
 * in bank 22, and read as bank 23's bytes at that address (2026-12-23).
 *
 * A pitch is a number of Hz (1-24411) or a note name: a letter A-G,
 * then + (sharp, or #) or - (flat), any number of them, then the octave
 * 0-8 (4 if left out). C4 is middle C, A4 440 Hz, as in PLAY. pitch_of
 * reads one; psg_word and fm_note give it as a PSG frequency word or a
 * MIDI note for an FM voice. Mistakes name the pitch.
 */

/* PSG frequency words of C8 .. B8; lower octaves halve them */
static PITCH_CONST const uint16_t oct8[12] = {11237, 11905, 12613, 13363, 14157, 14999,
                                  15891, 16836, 17837, 18898, 20022, 21212};

/* the pitch: Hz (pt_hz), or a note name (pt_hz 0; semitone pt_s above
   C, 0-11, in octave pt_o, 0-8); fm_note's fraction: 64ths above it */
static PITCH_DATA uint16_t pt_hz = 0;
static PITCH_DATA uint8_t pt_s = 0, pt_frac = 0;
static PITCH_DATA int8_t pt_o = 0;

static void pitch_of(obj x)
{
    if (num_is_number_obj(x)) {
        num nv;
        int32_t hz;
        if (!num_of(x, &nv) || !num_to_int(&nv, &hz) || hz < 1 || hz > SND_MAX_HZ)
            err_bad_input(x);
        pt_hz = (uint16_t)hz;
        return;
    }
    if (!is_word(x))
        err_bad_input(x);
    pt_hz = 0;
    char *t = txt_a;
    uint8_t n = obj_text(x, t);
    /* semitones above C for a..g */
    static PITCH_CONST const uint8_t semi[7] = {9, 11, 0, 2, 4, 5, 7};
    char c = (char)(t[0] | 0x20);   /* lower case */
    if (n == 0 || c < 'a' || c > 'g')
        err_bad_input(x);
    int8_t s = (int8_t)semi[c - 'a'];
    uint8_t k = 1;
    for (; k < n && (t[k] == '+' || t[k] == '#' || t[k] == '-'); ++k)
        s = (int8_t)(s + (t[k] == '-' ? -1 : 1));
    int8_t o = 4;
    if (k < n) {
        if (k + 1 != n || t[k] < '0' || t[k] > '8')
            err_bad_input(x);
        o = (int8_t)(t[k] - '0');
    }
    /* b+ is the next octave's c, c- the last one's b: folded once each
       way, not in a loop (LLVM makes the loop a divide, which pulls a
       runtime routine into resident RAM); a dozen sharps is a mistake */
    if (s >= 12) {
        s = (int8_t)(s - 12);
        ++o;
    }
    if (s < 0) {
        s = (int8_t)(s + 12);
        --o;
    }
    if (s < 0 || s >= 12 || o < 0 || o > 8)
        err_bad_input(x);
    pt_s = (uint8_t)s;
    pt_o = o;
}

/* the pitch as a PSG frequency word */
static uint16_t psg_word(void)
{
    if (pt_hz)
        return SND_FREQ_WORD(pt_hz);
    uint8_t sh = (uint8_t)(8 - pt_o);
    uint16_t f = oct8[pt_s];
    return sh ? (uint16_t)((f + (1u << (sh - 1))) >> sh) : f;
}

/* the pitch as a MIDI note for an FM voice (pt_frac: 64ths above it);
   x (the pitch) is the mistake if the FM voices can't reach it */
static uint8_t fm_note(obj x)
{
    pt_frac = 0;
    if (pt_hz) {
        /* Hz to a frequency word 1024 times over, doubled up into the
           table's octave (8) to find the octave, then the semitone and
           the fraction between it and the next */
        uint32_t f = (uint32_t)pt_hz * 2749u;
        int8_t o = 8;
        while (f < ((uint32_t)oct8[0] << 10)) {
            f <<= 1;
            if (--o < 0)
                err_bad_input(x);
        }
        uint16_t w = (uint16_t)(f >> 10);
        if (w >= 2u * oct8[0])
            err_bad_input(x);
        uint8_t s = 11;
        while (w < oct8[s])
            --s;
        uint16_t lo = oct8[s], hi = s == 11 ? 2u * oct8[0] : oct8[s + 1];
        pt_frac = (uint8_t)udiv16((uint16_t)((w - lo) << 5), (uint16_t)((hi - lo) >> 1));
        if (pt_frac > 63)
            pt_frac = 63;
        pt_s = s;
        pt_o = o;
    }
    uint8_t m = (uint8_t)(12 * (pt_o + 1) + pt_s);
    if (m < FM_MIDI_LO || m > FM_MIDI_HI || (m == FM_MIDI_HI && pt_frac))
        err_bad_input(x);
    return m;
}
