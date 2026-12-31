/* dos.c — the drive's status, its commands and directory listings
   (dos.h), through the KERNAL and CMDR-DOS; in DOS_BANK if defined. Part
   of x16-kit (MIT licence; see README.md). From X16 Logo's hal/x16/dir.c
   and dos.h.

   A listing comes as a BASIC program, as for DOS"$": a load address,
   then one line per entry: link (2 bytes, 0 at the end), size in blocks
   (2), then text up to a 0: "NAME"  TYPE. The first line is the disk's
   name, the last "BLOCKS FREE." (no quotes): both skipped. The command:
   $:pattern (=D for folders only). A folder is listed by changing into
   it first (CD:path) and back after (CD:.. once for each part of the
   path): x16emu's PC folder doesn't take a path in the listing command
   (CMDR-DOS on an SD card would: $//path/:pattern). */
#include "dos.h"

#if defined(__mos__)
#if defined(DOS_BANK)
DOS_PLACE(DOS_BANK)
#endif

#include <cbm.h>

__attribute__((noinline)) uint8_t dos_status(char *msg, uint8_t max)
{
    cbm_k_setnam("");
    cbm_k_setlfs(DOS_CMD_LFN, DOS_DRIVE, 15);
    if (cbm_k_open())
        return 99;
    cbm_k_chkin(DOS_CMD_LFN);
    uint8_t a = cbm_k_chrin(), b = cbm_k_chrin();
    uint8_t code = (uint8_t)((a - '0') * 10 + (b - '0'));
    uint8_t n = 0;
    if (msg && max > 2) {
        msg[n++] = (char)a;
        msg[n++] = (char)b;
    }
    while (!(cbm_k_readst() & 0x40)) { /* the rest of the message */
        uint8_t c = cbm_k_chrin();
        if (c == 0x0D)
            break;
        if (msg && n + 1 < max)
            msg[n++] = (char)c;
    }
    if (msg && max)
        msg[n] = 0;
    cbm_k_clrch();
    cbm_k_close(DOS_CMD_LFN);
    return code;
}

__attribute__((noinline)) uint8_t dos_command_msg(const char *cmd, char *msg, uint8_t max)
{
    cbm_k_setnam(cmd);
    cbm_k_setlfs(DOS_CMD_LFN, DOS_DRIVE, 15);
    if (cbm_k_open())
        return 99;
    cbm_k_close(DOS_CMD_LFN);
    return dos_status(msg, max);
}

uint8_t dos_command(const char *cmd) { return dos_command_msg(cmd, 0, 0); }

static bool dir_first;
static uint8_t dir_depth; /* CD:.. to do when the listing ends */

static uint8_t dir_byte(bool *end)
{
    uint8_t c = cbm_k_chrin();
    if (cbm_k_readst())
        *end = true;
    return c;
}

/* back to the folder the listing started in */
static void dir_close_cd(void)
{
    static const char up[] = "CD:..";
    for (; dir_depth > 0; --dir_depth)
        dos_command(up);
}

__attribute__((noinline)) bool dos_dir_open(const char *path, const char *pattern, bool dirs_only)
{
#if defined(DOS_CMD_BUF)
    char *cmd = DOS_CMD_BUF; /* the program's (dos_place.h) */
#else
    char cmd[DOS_CMD_MAX + 12]; /* briefly, on the C stack */
#endif
    char *p = cmd;
    dir_depth = 0;
    if (*path) { /* CD:path */
        *p++ = 'C';
        *p++ = 'D';
        *p++ = ':';
        dir_depth = 1;
        for (; *path && p < cmd + DOS_CMD_MAX + 3; ++path) {
            if (*path == '/')
                ++dir_depth;
            *p++ = *path;
        }
        *p = 0;
        if (dos_command(cmd) >= 20)
            return false; /* no such folder */
        p = cmd;
    }
    *p++ = '$';
    *p++ = ':';
    if (!*pattern)
        *p++ = '*';
    while (*pattern && p < cmd + DOS_CMD_MAX + 8)
        *p++ = *pattern++;
    if (dirs_only) {
        *p++ = '=';
        *p++ = 'D';
    }
    *p = 0;
    cbm_k_setnam(cmd);
    cbm_k_setlfs(DOS_DIR_LFN, DOS_DRIVE, 0);
    if (cbm_k_open() || dos_status(0, 0) >= 20) {
        cbm_k_close(DOS_DIR_LFN);
        dir_close_cd();
        return false;
    }
    bool end = false;
    cbm_k_chkin(DOS_DIR_LFN);
    dir_byte(&end); /* the load address */
    dir_byte(&end);
    cbm_k_clrch();
    dir_first = true;
    return !end;
}

__attribute__((noinline)) bool dos_dir_next(char *name, uint8_t max, bool *is_dir)
{
    bool end = false, found = false;
    cbm_k_chkin(DOS_DIR_LFN);
    while (!found && !end) {
        uint8_t lo = dir_byte(&end), hi = dir_byte(&end);
        if (end || (lo == 0 && hi == 0))
            break;
        dir_byte(&end); /* size in blocks */
        dir_byte(&end);
        uint8_t q = 0, n = 0, t = 0;
        char type[4] = {0, 0, 0, 0};
        uint8_t c;
        while (!end && (c = dir_byte(&end)) != 0) {
            if (c == '"') {
                ++q;
            } else if (q == 1) {
                if (n + 1 < max)
                    name[n++] = (char)c;
            } else if (q == 2 && c != ' ' && t < 3) {
                type[t++] = (char)c;
            }
        }
        name[n] = 0;
        if (dir_first) { /* the disk's name */
            dir_first = false;
            continue;
        }
        if (q < 2) /* BLOCKS FREE. */
            continue;
        *is_dir = type[0] == 'D' && type[1] == 'I' && type[2] == 'R';
        found = true;
    }
    cbm_k_clrch();
    return found;
}

__attribute__((noinline)) void dos_dir_close(void)
{
    cbm_k_close(DOS_DIR_LFN);
    /* the status read: a listing that found nothing leaves an error
       there, which the next one's open would take as its own (X16 Logo:
       DIRS in a folder without folders, then FILES, failed, 2026-12-20) */
    (void)dos_status(0, 0);
    dir_close_cd();
}
#endif
