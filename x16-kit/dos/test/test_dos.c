/* test_dos.c — dos's host test: look.h on a PC folder (dos_host.c),
   which must print what the X16 does (example/tests/look.expected;
   test.sh compares). Part of x16-kit (MIT licence; see ../README.md). */
#include "../example/look.h"

int main(int argc, char **argv)
{
    if (argc > 1)
        dos_host_root = argv[1];
    look();
    return 0;
}
