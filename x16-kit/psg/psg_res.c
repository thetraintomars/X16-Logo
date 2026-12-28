/* psg_res.c — psg's resident part on the X16: the test checksum (with
   PSG_CHECKSUM), which other sound code in any bank may add to. Part of
   x16-kit (MIT licence; see README.md). */
#include "psg.h"
#if defined(__mos__) && defined(PSG_CHECKSUM)
uint16_t snd_sum1, snd_sum2;
uint32_t snd_checksum(void) { return ((uint32_t)snd_sum2 << 16) | snd_sum1; }

void snd_sum_byte(uint8_t b)
{
    snd_sum1 += b;
    snd_sum2 += snd_sum1;
}
#endif
