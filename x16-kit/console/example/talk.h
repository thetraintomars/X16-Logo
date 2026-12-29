/* talk.h — what both console's host test (test/test_console.c) and its
   X16 example (example/talk.c) do and print: lines printed until the
   80 x 60 screen scrolls, the split layout's strip, a line typed and
   edited, the history, STOP, MORE's page, 40 x 30; then rows of the text
   map as VERA (or the PC's array) has them, their characters and the
   first cell's colours. Part of x16-kit (MIT licence; see ../README.md). */
#ifndef CONSOLE_TALK_H
#define CONSOLE_TALK_H

#include <stdio.h>
#include <string.h>

#include "console.h"

/* row y of the text map: its characters (trailing spaces dropped) and
   the first cell's colours (the program's: VERA, or the PC's array) */
static void map_row(uint8_t y, char *out, uint8_t *attr);

/* the keys, X16 codes (0: none yet, a frame) */
static const unsigned char keys[] = {
    'a', 'b', 'c', 0x9D, 'X', 0x13, '>', 0x0D,  /* abc Left X Home > Return: ">abXc" */
    0x91, 0x91, 0x11, 0x0D,                      /* Up Up Down Return: the newer line */
    'z', 'z', 0x03,                              /* STOP: abandoned */
    ' ', 'q',                                    /* MORE: a page more, then stop */
};
static uint8_t next;
int script_key(void) { return next < sizeof keys ? keys[next++] : 0x0D; }
static const char *const hist[] = {"newer", "older"};
int script_history(uint8_t back, char *buf, uint16_t max)
{
    (void)max;
    if (back >= 2)
        return -1;
    strcpy(buf, hist[back]);
    return (int)strlen(buf);
}

static char report[2048];
static uint16_t rlen;
#define SAY(...) (rlen += (uint16_t)snprintf(report + rlen, sizeof report - rlen, __VA_ARGS__))

static void rows(const char *what, uint8_t from, uint8_t to)
{
    char s[90];
    uint8_t a;
    for (uint8_t y = from; y < to; y++) {
        map_row(y, s, &a);
        SAY("%s %u %02x |%s|\n", what, y, a, s);
    }
}

static void talk(void)
{
    char buf[80];
    int n;
    con_init();
    con_resize(true); /* 80 x 60 */
    for (uint8_t i = 0; i < 62; i++) { /* two more than the screen: it scrolls */
        con_puts("line ");
        con_putu(i);
        con_putc('\n');
    }
    rows("scrolled", 0, 1);
    rows("scrolled", 57, 60);
    screen_set(SCREEN_SPLIT);
    uint8_t x, y;
    con_cursor(&x, &y);
    SAY("split: mode %u cursor %u,%u\n", screen_get(), x, y);
    rows("split", 49, 51);
    n = con_readline(buf, sizeof buf);
    SAY("line %d [%s]\n", n, buf);
    n = con_readline(buf, sizeof buf);
    SAY("recalled %d [%s]\n", n, buf);
    n = con_readline(buf, sizeof buf);
    SAY("stopped %d\n", n);
    rows("typed", 56, 60);
    screen_set(SCREEN_TEXT);
    con_clear_text();
    con_more_start();
    for (uint8_t i = 0; i < 130; i++) { /* two pages and more: a page, then q */
        con_putu(i);
        con_putc('\n');
    }
    SAY("more stopped %u\n", con_more_stopped()); /* (as a program asks while it runs) */
    con_more_end();
    rows("more", 57, 60);
    con_resize(false); /* 40 x 30 */
    con_puts("forty columns: the 41st character goes on the next row!");
    rows("forty", 0, 2);
    SAY("set cursor %u %u\n", con_set_cursor(5, 3), con_set_cursor(40, 3));
}

#endif
