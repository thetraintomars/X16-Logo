#ifndef SELFTEST_H
#define SELFTEST_H

#include <stdint.h>

/* Run the hardware smoke test; returns number of failed checks. */
uint8_t selftest_run(void);

#endif
