/* console_host.c — the console on a PC (console_io.h): VRAM as an
   array, for a program's tests. Part of x16-kit (MIT licence; see
   README.md). */
#include <stdint.h>

uint8_t con_host_vram[0x20000];
uint32_t con_host_at;
uint8_t con_host_step;
