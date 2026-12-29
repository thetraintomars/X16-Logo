/* dos.h — the X16's disk drive through CMDR-DOS (an SD card, or the
   PC folder x16emu serves): its status, DOS commands, and directory
   listings, a folder or a pattern at a time. Part of x16-kit (MIT
   licence; see README.md). From X16 Logo's hal/x16/dir.c and dos.h
   (DIR, FILES, DIRS, ERASEFILE), which build from it, as X16 Forth's DIR,
   FILES, CD and DOS" do.

   The commands are CMDR-DOS's, sent on the command channel (15):
   "CD:name" (a folder; "CD:.." up, "CD://" the top), "S:name" (erase),
   "R:new=old" (rename), "MD:name", "RD:name" (make, remove a folder),
   "C:new=old" (copy) ...; its answer is a status, "00, OK,00,00" or an
   error (20 and up: 62 no such file, 30-34 a bad command). */
#ifndef DOS_H
#define DOS_H

#include <stdbool.h>
#include <stdint.h>

#include "dos_place.h"

/* the drive's status: its code (0 OK, 1 files scratched, 20 and up an
   error; 99: no drive), and its whole message (without the CR) into msg
   (max bytes, NUL-ended) if msg isn't 0 */
uint8_t dos_status(char *msg, uint8_t max);
/* a command on the command channel ("CD:..", "S:name" ...): the status
   code that follows (dos_status's message, if wanted, is gone: read it
   with dos_command_msg) */
uint8_t dos_command(const char *cmd);
uint8_t dos_command_msg(const char *cmd, char *msg, uint8_t max);

/* a listing, one at a time: of folder path ("" this one; a path with /s
   is changed into first and back after, as x16emu's PC folder won't
   take a path in the listing command), the names matching pattern (* and
   ?; "" every one), folders only if dirs_only: false if it can't be
   read. dos_dir_next: the next entry's name (max bytes, NUL-ended) and
   whether it is a folder, false at the end; dos_dir_close ends it. The
   strings must be readable from DOS_BANK (resident, or in it). */
bool dos_dir_open(const char *path, const char *pattern, bool dirs_only);
bool dos_dir_next(char *name, uint8_t max, bool *is_dir);
void dos_dir_close(void);

#if !defined(__mos__)
/* a PC: the drive is this folder (default "."); commands CD, S, MD, RD */
extern const char *dos_host_root;
#endif

#endif
