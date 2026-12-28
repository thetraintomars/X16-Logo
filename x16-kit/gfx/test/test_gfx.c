/* test_gfx.c — gfx's host test: the drawing code, on a PC, through
   gfx_host.c's VRAM array. Part of x16-kit (MIT licence; see
   ../README.md). Prints each of example/pictures.h's pictures'
   checksums, which must be what the X16 prints for them
   (example/tests/draw.expected: `make` in this folder compares both),
   then checks a few things that must hold whatever the pictures.

   cc -O2 -I.. -DGFX_FILL -o test_gfx test_gfx.c ../gfx*.c && ./test_gfx */
#include <stdio.h>

#include "../example/pictures.h"
#include "gfx.h"

uint16_t gfx_host_pal[256]; /* gfx_io.h: the program's palette */

static int failed;

static void check(int ok, const char *what)
{
    if (!ok) {
        printf("FAIL %s\n", what);
        failed = 1;
    }
}

int main(void)
{
    uint8_t n;
    int16_t x;
    set_palette();
    for (n = 0; n < N_PICTURES; n++) {
        picture(n);
        printf("picture %u: %08lX\n", n, (unsigned long)gfx_checksum());
    }
    /* XOR the same line twice: the screen is as it was */
    gfx_set_mode(GFX_LORES);
    check(gfx_checksum() == 0, "a cleared screen's checksum is 0");
    gfx_xor = GFX_XOR;
    gfx_line(3, 7, 300, 211, 0x3C);
    gfx_line(3, 7, 300, 211, 0x3C);
    gfx_xor = 0;
    check(gfx_checksum() == 0, "XOR twice leaves nothing (320x240)");
    gfx_set_mode(GFX_HIRES);
    gfx_xor = GFX_XOR;
    gfx_line(5, 400, 630, 9, 177);
    gfx_line(5, 400, 630, 9, 177);
    gfx_xor = 0;
    check(gfx_checksum() == 0, "XOR twice leaves nothing (640x480)");
    /* plot, then read; off the screen is 0 */
    gfx_set_mode(GFX_LORES);
    gfx_plot(10, 20, 99);
    check(gfx_read(10, 20) == 99, "read gives what plot drew");
    check(gfx_read(-1, 20) == 0 && gfx_read(320, 0) == 0, "read off the screen is 0");
    gfx_set_mode(GFX_HIRES);
    gfx_plot(10, 20, 242);
    check(gfx_read(10, 20) == 242, "640x480: read gives a solid colour back");
    /* scan: how far to the first pixel that is (or isn't) a colour */
    gfx_set_mode(GFX_LORES);
    gfx_span(50, 59, 5, 9);
    check(gfx_scan(40, 100, 5, 9, true) == 10, "scan right to the first 9");
    check(gfx_scan(50, 100, 5, 9, false) == 10, "scan right past the 9s");
    check(gfx_scan(70, 40, 5, 9, true) == 11, "scan left to the first 9");
    check(gfx_scan(40, 45, 5, 9, true) == 6, "scan: none found, all counted");
    /* clipping: a line wholly off the screen draws nothing */
    gfx_set_mode(GFX_LORES);
    gfx_line(-100, -5, 500, -5, 1);
    check(gfx_checksum() == 0, "a line off the screen draws nothing");
    for (x = -10; x < 400; x += 37)
        gfx_plot(x, 239, 1);
    check(gfx_read(318, 239) == 0 && gfx_read(27, 239) == 1 && gfx_read(286, 239) == 1, "plot clips and draws");
    puts(failed ? "test_gfx: FAILED" : "test_gfx: all checks passed");
    return failed;
}
