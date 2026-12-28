/* song_drums.c — the drum kit's names: song_drum (song.h). In
   SONG_NAMES_BANK on the X16 if defined, else SONG_BANK (song_place.h);
   the same on a PC. Part of x16-kit (MIT licence; see README.md). From
   X16 Logo's prims/drums.c.

   A drum is a General MIDI percussion note, 25-87, the numbers the X16
   ROM's drum kit (ym_setdrum) and any MIDI drum machine use. The common
   ones have names; every one is also drumNN (drum36 is the kick). */
#include "song_place.h"
#if defined(__mos__) && defined(SONG_NAMES_BANK)
SONG_PLACE(SONG_NAMES_BANK)
#elif defined(__mos__) && defined(SONG_BANK)
SONG_PLACE(SONG_BANK)
#endif

#include "song.h"

/* the names, each ended by a 0, and their General MIDI numbers */
static const char names[] =
    "kick\0snare\0rim\0clap\0hat\0pedalhat\0openhat\0crash\0ride\0splash\0"
    "tom1\0tom2\0tom3\0tom4\0tom5\0tom6\0cowbell\0tambourine\0shaker\0"
    "bongo\0conga\0woodblock\0claves\0triangle\0";
static const uint8_t gm[] = {36, 38, 37, 39, 42, 44, 46, 49, 51, 55, 50, 48,
                             47, 45, 43, 41, 56, 54, 82, 60, 63, 76, 75, 81};

uint8_t song_drum(const char *s, uint8_t n)
{
    if (n == 6 && s[0] == 'd' && s[1] == 'r' && s[2] == 'u' && s[3] == 'm' && s[4] >= '0' &&
        s[4] <= '9' && s[5] >= '0' && s[5] <= '9') {
        uint8_t g = (uint8_t)((s[4] - '0') * 10 + s[5] - '0');
        return g >= 25 && g <= 87 ? g : 0;
    }
    const char *p = names;
    for (uint8_t i = 0; i < sizeof gm; ++i) {
        uint8_t k = 0;
        while (k < n && p[k] == s[k])
            ++k;
        if (k == n && p[k] == 0)
            return gm[i];
        while (*p++)
            ;
    }
    return 0;
}
