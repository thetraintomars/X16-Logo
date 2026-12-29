/* edit_screen_host.c — the editor's screen on a PC (edit.h): kept in
   ed_host_cells for tests; with the environment variable
   EDIT_HOST_SHOW (default "EDIT_SCREEN") set, printed to stderr when the
   editor closes, for looking at by hand. Part of x16-kit (MIT licence;
   see README.md). From X16 Logo's hal/host/hal_host.c. */
#include <stdio.h>
#include <stdlib.h>

#include "edit.h"

#if !defined(EDIT_HOST_SHOW)
#define EDIT_HOST_SHOW "EDIT_SCREEN"
#endif

char ed_host_cells[ED_ROWS][ED_COLS];
uint8_t ed_up;

void ed_screen(bool on)
{
    if (on == ed_up)
        return;
    ed_up = on;
    EDIT_ON_SCREEN(on);
    if (on || !getenv(EDIT_HOST_SHOW))
        return;
    for (int y = 0; y < ED_ROWS; ++y) {
        int n = ED_COLS;
        while (n > 0 && ed_host_cells[y][n - 1] == ' ')
            --n;
        fprintf(stderr, "|%.*s\n", n, ed_host_cells[y]);
    }
}

void ed_row(uint8_t y, const char *s, uint8_t n, bool reverse)
{
    (void)reverse;
    for (uint8_t x = 0; x < ED_COLS; ++x)
        ed_host_cells[y][x] = x < n ? s[x] : ' ';
}

void ed_cursor(uint8_t x, uint8_t y, bool on) { (void)x, (void)y, (void)on; }
