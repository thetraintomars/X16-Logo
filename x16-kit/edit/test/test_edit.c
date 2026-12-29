/* test_edit.c — edit's host test: write.h on a PC (the screen kept in
   ed_host_cells), which must print what the X16 does
   (example/tests/write.expected; test.sh compares). Part of x16-kit (MIT
   licence; see ../README.md). */
#include "../example/write.h"

static void screen_row(uint8_t y, char *out)
{
    uint8_t n = ED_COLS;
    while (n > 0 && ed_host_cells[y][n - 1] == ' ')
        --n;
    memcpy(out, ed_host_cells[y], n);
    out[n] = 0;
}

int main(void)
{
    write();
    return 0;
}
