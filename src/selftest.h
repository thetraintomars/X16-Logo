/* selftest.h — the hardware smoke test (SELFTEST.PRG on the X16,
   `logo --selftest` on the host; `make emu-test`): banked RAM, VERA
   bitmap and sprite, a PSG beep, through the HAL only, so a new port
   can run it before the interpreter. */
#ifndef SELFTEST_H
#define SELFTEST_H

#include <stdint.h>

/* Run the hardware smoke test; returns number of failed checks. */
uint8_t selftest_run(void);

#endif
