/* vsync.h — x16-kit/vsync from C (vsync.S has the rules for tasks).
   Part of x16-kit (MIT licence; see README.md). */
#ifndef VSYNC_H
#define VSYNC_H

#include <stdint.h>

extern volatile uint8_t vs_on; /* 1 while the dispatcher is installed */
void vs_install(void);         /* in VS_INSTALL_SECTION; once, later calls return */
void vs_remove(void);          /* resident; at exit */

#endif
