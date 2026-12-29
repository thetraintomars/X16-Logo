/* test_motion.c — sprite's motion host test: move.h on a PC (the task in
   C: sprite_motion.c), which must print what the X16 does
   (example/tests/move.expected; test.sh compares). Part of x16-kit (MIT
   licence; see ../README.md). */
#include "../example/move.h"

int main(void)
{
    move();
    return 0;
}
