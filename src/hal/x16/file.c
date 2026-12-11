/* file.c — text files through the KERNAL and CMDR-DOS (SD card, or the
   host filesystem in x16emu): the Logo library (LOGOLIB/NAME.LG), LOAD,
   SAVE and, later, OPENREAD/OPENWRITE.

   Up to HAL_FILES files are open at once. Handle h uses logical file
   and secondary address FIRST_LFN + h (4-9) on drive 8; the test build's
   TEST.LG input and output use 2 and 3, and the drive's command channel
   is 15. Every read or write selects its channel (CHKIN/CHKOUT ... CLRCHN),
   so open files never get in each other's way.

   Lines are read up to '\n' or '\r' (either ends a line); written lines
   end with '\n', so files can be edited on a PC.

   Low RAM: opening, reading and closing run from code bank 7 (BANKED,
   with the REPL that reads files most), behind small resident wrappers
   at the end of this file; hal_fputc and hal_feof stay resident, as
   console output (con_putc) can be sent to a file from any bank. */
#include <cbm.h>

#include "core/bank.h"
#include "hal/hal.h"

#if defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#define BANKED
#else
#define BANKED __attribute__((section(".bank7.text"), noinline))
#endif

#define FIRST_LFN 4
#define CMD_LFN   15
#define DIR_LFN   11   /* the directory listing (secondary address 0) */
#define DRIVE     8

static bool in_use[HAL_FILES];
static bool at_eof[HAL_FILES];

/* the drive's status code (00 = OK, 62 = file not found, ...) */
static BANKED uint8_t dos_status(void)
{
    cbm_k_setnam("");
    cbm_k_setlfs(CMD_LFN, DRIVE, 15);
    if (cbm_k_open())
        return 99;
    cbm_k_chkin(CMD_LFN);
    uint8_t code = (uint8_t)((cbm_k_chrin() - '0') * 10);
    code = (uint8_t)(code + (cbm_k_chrin() - '0'));
    while (!(cbm_k_readst() & 0x40) && cbm_k_chrin() != 0x0D)
        ;   /* rest of the message */
    cbm_k_clrch();
    cbm_k_close(CMD_LFN);
    return code;
}

static BANKED int8_t fopen_b(const char *name, char mode)
{
    int8_t h = 0;
    while (h < HAL_FILES && in_use[h])
        ++h;
    if (h == HAL_FILES)
        return -1;   /* all in use */
    /* writing: "@:" replaces an existing file, ",S,W" opens it to
       write; appending: ",S,A" */
    char wname[HAL_NAME_MAX + 7];   /* briefly, on the C stack */
    if (mode != 'r') {
        char *p = wname;
        if (mode == 'w') {
            *p++ = '@';
            *p++ = ':';
        }
        for (const char *s = name; *s && p < wname + 2 + HAL_NAME_MAX; ++s)
            *p++ = *s;
        *p++ = ',';
        *p++ = 'S';
        *p++ = ',';
        *p++ = mode == 'w' ? 'W' : 'A';
        *p = 0;
        name = wname;
    }
    uint8_t lfn = (uint8_t)(FIRST_LFN + h);
    cbm_k_setnam(name);
    cbm_k_setlfs(lfn, DRIVE, lfn);
    if (cbm_k_open())
        return -1;
    if (dos_status() >= 20) {   /* 00-19 are OK messages */
        cbm_k_close(lfn);
        return -1;
    }
    in_use[h] = true;
    at_eof[h] = false;
    return h;
}

static BANKED int freadline_b(int8_t h, char *buf, uint16_t max)
{
    if (at_eof[h])
        return -1;
    uint16_t n = 0;
    bool got_line = false;
    cbm_k_chkin((uint8_t)(FIRST_LFN + h));
    for (;;) {
        uint8_t c = cbm_k_chrin();
        uint8_t st = cbm_k_readst();
        if (st & ~0x40) {             /* error: no byte */
            at_eof[h] = true;
            break;
        }
        if (c == '\n' || c == '\r')
            got_line = true;
        else if (n + 1 < max)
            buf[n++] = (char)c;
        if (st & 0x40) {              /* that was the last byte */
            at_eof[h] = true;
            break;
        }
        if (got_line)
            break;
    }
    cbm_k_clrch();
    buf[n] = 0;
    if (at_eof[h] && n == 0 && !got_line)
        return -1;
    return n;
}

static BANKED int fgetc_b(int8_t h)
{
    if (at_eof[h])
        return -1;
    cbm_k_chkin((uint8_t)(FIRST_LFN + h));
    uint8_t c = cbm_k_chrin();
    uint8_t st = cbm_k_readst();
    cbm_k_clrch();
    if (st & ~0x40) {   /* error: no byte */
        at_eof[h] = true;
        return -1;
    }
    if (st & 0x40)      /* that was the last byte */
        at_eof[h] = true;
    return c == '\r' ? '\n' : c;
}

bool hal_feof(int8_t h) { return at_eof[h]; }

/* CHKOUT makes the drive listen on the file's channel; CIOUT then sends
   the byte, as CHROUT would, but without passing through CHROUT itself,
   which x16emu -echo copies to the test log (the file's contents would
   show up as console output in the emulator tests). */
bool hal_fputc(int8_t h, char c)
{
    cbm_k_chkout((uint8_t)(FIRST_LFN + h));
    cbm_k_ciout((uint8_t)c);
    uint8_t st = cbm_k_readst();
    cbm_k_clrch();
    return st == 0;
}

static BANKED void fclose_b(int8_t h)
{
    if (h < 0 || h >= HAL_FILES || !in_use[h])
        return;
    cbm_k_close((uint8_t)(FIRST_LFN + h));
    in_use[h] = false;
}

/* ---- directory listings ------------------------------------------------
   CMDR-DOS gives a listing as a BASIC program, as for DOS"$": a load
   address, then one line per entry: link (2 bytes, 0 at the end), size
   in blocks (2), then text up to a 0: "NAME"  TYPE. The first line is
   the disk's name, the last "BLOCKS FREE." (no quotes): both skipped.
   The command: $:pattern [=D for folders only]. A folder is listed by
   changing into it first (CD:path on the command channel) and back
   after (CD:.. once for each part of the path): x16emu's host
   filesystem doesn't take a path in the listing command (CMDR-DOS on an
   SD card would: $//path/:pattern). */
static bool dir_first;
static uint8_t dir_depth;   /* CD:.. to do when the listing ends */

/* a DOS command on the command channel ("CD:..."); true if it worked */
static BANKED bool dos_command(const char *cmd)
{
    cbm_k_setnam(cmd);
    cbm_k_setlfs(CMD_LFN, DRIVE, 15);
    if (cbm_k_open())
        return false;
    cbm_k_close(CMD_LFN);
    return dos_status() < 20;
}

static BANKED uint8_t dir_byte(bool *end)
{
    uint8_t c = cbm_k_chrin();
    if (cbm_k_readst())
        *end = true;
    return c;
}

/* back to the folder the listing started in */
static BANKED void dir_close_cd(void)
{
    static const char up[] = "CD:..";
    for (; dir_depth > 0; --dir_depth)
        dos_command(up);
}

static BANKED bool dir_open_b(const char *path, const char *pattern, bool dirs_only)
{
    char cmd[HAL_NAME_MAX + 12];   /* briefly, on the C stack */
    char *p = cmd;
    dir_depth = 0;
    if (*path) {   /* CD:path */
        *p++ = 'C';
        *p++ = 'D';
        *p++ = ':';
        dir_depth = 1;
        for (; *path && p < cmd + HAL_NAME_MAX + 3; ++path) {
            if (*path == '/')
                ++dir_depth;
            *p++ = *path;
        }
        *p = 0;
        if (!dos_command(cmd))
            return false;   /* no such folder */
        p = cmd;
    }
    *p++ = '$';
    *p++ = ':';
    if (!*pattern)
        *p++ = '*';
    while (*pattern && p < cmd + HAL_NAME_MAX + 8)
        *p++ = *pattern++;
    if (dirs_only) {
        *p++ = '=';
        *p++ = 'D';
    }
    *p = 0;
    cbm_k_setnam(cmd);
    cbm_k_setlfs(DIR_LFN, DRIVE, 0);
    if (cbm_k_open() || dos_status() >= 20) {
        cbm_k_close(DIR_LFN);
        dir_close_cd();
        return false;
    }
    bool end = false;
    cbm_k_chkin(DIR_LFN);
    dir_byte(&end);   /* the load address */
    dir_byte(&end);
    cbm_k_clrch();
    dir_first = true;
    return !end;
}

static BANKED bool dir_next_b(char *name, uint8_t max, bool *is_dir)
{
    bool end = false, found = false;
    cbm_k_chkin(DIR_LFN);
    while (!found && !end) {
        uint8_t lo = dir_byte(&end), hi = dir_byte(&end);
        if (end || (lo == 0 && hi == 0))
            break;
        dir_byte(&end);   /* size in blocks */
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
        if (dir_first) {   /* the disk's name */
            dir_first = false;
            continue;
        }
        if (q < 2)         /* BLOCKS FREE. */
            continue;
        *is_dir = type[0] == 'D' && type[1] == 'I' && type[2] == 'R';
        found = true;
    }
    cbm_k_clrch();
    return found;
}

static BANKED void dir_close_b(void)
{
    cbm_k_close(DIR_LFN);
    dir_close_cd();
}

/* ---- resident entry points (bank.h rule 2) --------------------------- */

__attribute__((noinline)) int8_t hal_fopen(const char *name, char mode)
{
    return FAR(BANK_REPL, fopen_b(name, mode));
}

__attribute__((noinline)) int hal_fgetc(int8_t h) { return FAR(BANK_REPL, fgetc_b(h)); }

__attribute__((noinline)) int hal_freadline(int8_t h, char *buf, uint16_t max)
{
    return FAR(BANK_REPL, freadline_b(h, buf, max));
}

__attribute__((noinline)) void hal_fclose(int8_t h) { FARV(BANK_REPL, fclose_b(h)); }

__attribute__((noinline)) bool hal_dir_open(const char *path, const char *pattern, bool dirs_only)
{
    return FAR(BANK_REPL, dir_open_b(path, pattern, dirs_only));
}

__attribute__((noinline)) bool hal_dir_next(char *name, uint8_t max, bool *is_dir)
{
    return FAR(BANK_REPL, dir_next_b(name, max, is_dir));
}

__attribute__((noinline)) void hal_dir_close(void) { FARV(BANK_REPL, dir_close_b()); }
