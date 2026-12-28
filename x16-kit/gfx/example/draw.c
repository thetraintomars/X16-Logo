/* draw.c — gfx's X16 example: draws example/pictures.h's pictures in
   both modes and prints each one's checksum, which must be what the host
   test prints (test/test_gfx.c): the same code makes the same bytes.
   Part of x16-kit (MIT licence; see ../README.md). Everything resident
   (no gfx_config.h). Run under x16-kit/emutest's emutest.sh, which
   compares the output with tests/draw.expected (`make` in this folder).

   gfx's 320x240 is the KERNAL's screen mode $80, kept as it is the first
   time gfx_set_mode is called: so a program sets mode $80 first. */
#include <cbm.h>
#include <cx16.h>
#include <stdio.h>

#include "../../emutest/emutest.h"
#include "gfx.h"
#include "pictures.h"

int main(void)
{
    uint8_t n;
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    cx16_k_screen_mode_set(0x80);
    set_palette();
    emutest_begin();
    for (n = 0; n < N_PICTURES; n++) {
        picture(n);
        printf("picture %u: %08lX\n", n, (unsigned long)gfx_checksum());
    }
    emutest_report();
    emutest_end();
    gfx_set_mode(GFX_LORES);
    cx16_k_screen_mode_set(0x00);
    return 0;
}
