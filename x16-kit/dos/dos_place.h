/* dos_place.h — dos's settings, from the program's dos_config.h (all
   optional). Part of x16-kit (MIT licence; see README.md).

     DOS_BANK      dos.c's code bank (resident if not defined): call it
                   from there or through far wrappers (X16 Logo: 18)
     DOS_DRIVE     the drive's device number (8)
     DOS_CMD_LFN   the command channel's logical file (15)
     DOS_DIR_LFN   the listing's logical file (11)
     DOS_CMD_MAX   the longest command or path with its pattern (80; at
                   most 243, as the DOS takes 255 characters in all)
     DOS_CMD_BUF   where dos_dir_open builds its command: an expression
                   giving DOS_CMD_MAX + 12 bytes of low RAM (the KERNAL
                   reads names there) that nothing else uses meanwhile
                   [a buffer on the C stack]; for a long DOS_CMD_MAX
                   where the C stack is small (X16 Logo: its pbuf)
   Read by C only. */
#ifndef DOS_PLACE_H
#define DOS_PLACE_H

#if defined(__has_include)
#if __has_include("dos_config.h")
#include "dos_config.h"
#endif
#endif

#if !defined(DOS_DRIVE)
#define DOS_DRIVE 8
#endif
#if !defined(DOS_CMD_LFN)
#define DOS_CMD_LFN 15
#endif
#if !defined(DOS_DIR_LFN)
#define DOS_DIR_LFN 11
#endif
#if !defined(DOS_CMD_MAX)
#define DOS_CMD_MAX 80
#endif

#define DOS_STR_(x) #x
#define DOS_STR(x) DOS_STR_(x)
#define DOS_PRAGMA_(b)                                                                             \
    _Pragma(DOS_STR(clang section text = DOS_STR(.bank##b.text) rodata = DOS_STR(.bank##b.rodata)))
#define DOS_PLACE(b) DOS_PRAGMA_(b)

#endif
