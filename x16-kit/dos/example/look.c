/* look.c — dos's X16 example: look.h on the drive x16emu serves (test.sh
   fills the folder), which must print what the host test does
   (test/test_dos.c). Part of x16-kit (MIT licence; see ../README.md). */
#include <cbm.h>

#include "../../emutest/emutest.h"
#include "look.h"

int main(void)
{
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    emutest_begin();
    look();
    emutest_report();
    emutest_end();
    return 0;
}
