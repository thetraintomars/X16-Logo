/* console_config.h — X16 Forth's settings for x16-kit/console (its
   console_place.h says what each means): the line editor and layouts in
   bank 6, the rest resident; the history (the
   lines typed, in bank 35: fcon.c), and while a key is waited for the
   moving turtles' trails drawn (fcon.c forth_con_frame). Output goes
   through fcon.c's f_putc, which turns Forth's codes into the console's
   (and in the test build echoes them through the KERNAL); the test
   build reads its own TEST.IN (main.c), so not CON_TEST_FILE. */
#ifndef FORTH_CONSOLE_CONFIG_H
#define FORTH_CONSOLE_CONFIG_H

#include <stdint.h>

/* the line editor and the layouts' work in bank 6 (with the screen words,
   where there was room), behind the kit's resident ways in */
#if defined(__mos__)
#define CON_LINEEDIT_BANK 6
#define CON_LAYOUT_BANK 6
#endif

void forth_con_frame(void);
int forth_history(uint8_t back, char *buf, uint16_t max);
#define CON_FRAME() forth_con_frame()

/* the test build: keys the console waits for (MORE's question, EDIT's
   F1 going back) come from TEST.IN, after the line, as EDIT's do
   (edit_config.h; fcon.c). Its prompt and ACCEPT read TEST.IN
   themselves, so nothing else asks. */
#if defined(FORTH_TEST_FILE)
uint8_t forth_test_getin(void);
#define CON_GETIN() forth_test_getin()
#endif
#define CON_HISTORY(back, buf, max) forth_history((back), (buf), (max))

#endif
