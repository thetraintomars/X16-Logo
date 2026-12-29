/* write.c — edit's X16 example: write.h, the editor's screen read back
   from its map in VRAM, which must print what the host test does
   (test/test_edit.c). Part of x16-kit (MIT licence; see ../README.md).
   Everything resident. */
#include <cbm.h>
#include <cx16.h>

#include "../../emutest/emutest.h"
#include "write.h"

static void screen_row(uint8_t y, char *out)
{
    uint32_t a = EDIT_MAP + (uint32_t)y * 256u;
    VERA.control = 0;
    VERA.address = (uint16_t)a;
    VERA.address_hi = (uint8_t)((a >> 16) & 1) | (2 << 4); /* step 2: the characters */
    uint8_t n = 0;
    for (uint8_t x = 0; x < ED_COLS; x++) {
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
    emutest_begin();
    write();
    emutest_report();
    emutest_end();
    return 0;
}
