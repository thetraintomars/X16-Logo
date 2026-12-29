/* talk.c — console's X16 example: talk.h on VERA, its text map read
   back, which must print what the host test does (test/test_console.c).
   The report is printed through the KERNAL after, the screen put back
   as it was (the console drew on the KERNAL's own map). Part of
   x16-kit (MIT licence; see ../README.md). Everything resident. */
#include <cbm.h>
#include <cx16.h>

#include "../../emutest/emutest.h"
#include "talk.h"

static void map_row(uint8_t y, char *out, uint8_t *attr)
{
    uint32_t a = ((uint32_t)VERA.layer1.mapbase << 9) + (uint32_t)y * 256u;
    uint8_t n = 0;
    VERA.control = 0;
    VERA.address = (uint16_t)(a + 1);
    VERA.address_hi = (uint8_t)((a + 1) >> 16) & 1;
    *attr = VERA.data0;
    VERA.address = (uint16_t)a;
    VERA.address_hi = (uint8_t)(((a >> 16) & 1) | (2 << 4));
    for (uint8_t x = 0; x < 80; x++) {
        out[x] = (char)VERA.data0;
        if (out[x] != ' ')
            n = (uint8_t)(x + 1);
    }
    out[n] = 0;
}

int main(void)
{
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    talk();
    cbm_k_chrout(0x93); /* the KERNAL's screen again, cleared */
    emutest_begin();
    for (const char *s = report; *s; s++)
        cbm_k_chrout(*s == '\n' ? 0x0D : (uint8_t)*s);
    emutest_report();
    emutest_end();
    return 0;
}
