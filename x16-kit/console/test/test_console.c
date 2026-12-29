/* test_console.c — console's host test: talk.h on a PC (console_io.h's
   array), which must print what the X16 does (example/tests/talk.expected;
   test.sh compares). Part of x16-kit (MIT licence; see ../README.md). */
#include "../example/talk.h"
#include "../console_io.h"

static void map_row(uint8_t y, char *out, uint8_t *attr)
{
    uint32_t a = 0x1B000UL + (uint32_t)y * 256u;
    uint8_t n = 0;
    *attr = con_host_vram[a + 1];
    for (uint8_t x = 0; x < 80; x++) {
        out[x] = (char)con_host_vram[a + 2u * x];
        if (out[x] != ' ')
            n = (uint8_t)(x + 1);
    }
    out[n] = 0;
}

int main(void)
{
    talk();
    fputs(report, stdout);
    return 0;
}
