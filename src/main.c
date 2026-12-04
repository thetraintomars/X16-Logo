/* main.c — X16 Logo entry point.
 *
 * Step 1: runs the hardware self-test. The Logo REPL replaces this in Step 2.
 */
#include "hal/hal.h"
#include "selftest.h"

int main(void)
{
    hal_init();
    uint8_t failures = selftest_run();

    con_puts("PRESS ANY KEY\n");
    /* Wait up to 10 s so unattended emulator runs still exit. */
    for (uint16_t t = 0; t < 10 * HAL_TICKS_PER_SEC; ++t) {
        if (con_poll() >= 0)
            break;
        hal_wait_ticks(1);
    }

    hal_shutdown();
    return failures ? 1 : 0;
}
