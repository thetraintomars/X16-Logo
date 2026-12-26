/* filepos.c — file positions through CMDR-DOS's command channel, for
   READPOS SETREADPOS WRITEPOS SETWRITEPOS and OPENUPDATE (file.c):
   "P" ch p0 p1 p2 p3 sets the position, "T" ch answers
   "07,pppppppp ssssssss,00,00" (position and size in hex; ROM R48 and
   later); ch is the file's secondary address. x16emu's host filesystem
   does the same. One position per file, for reading and writing.

   CMDR-DOS closes a file's channel once its last byte has been read
   (x16emu does too; the ROM's documentation: "once the EOF has been
   reached while reading, no further reads or writes are possible").
   So a file read to its end is opened again before its position is set
   or told: each file's name and mode are kept here for that.

   Code bank 11 (BANK_SOUND; in 21 until 2026-12-20, when the editor
   needed 21). */
#include <cbm.h>

#include "core/bank.h"
#include "hal/hal.h"

#if defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#define BANKED
#define BANKED_DATA
#else
#define BANKED __attribute__((section(".bank11.text"), noinline))
#define BANKED_DATA __attribute__((section(".bank11.data")))
#pragma clang section rodata = ".bank11.rodata"
#endif

#include "dos.h"
#include "file.h"

/* what each handle was opened as, to open it again */
static char fname[HAL_FILES][HAL_NAME_MAX + 1] BANKED_DATA;
static char fmode[HAL_FILES] BANKED_DATA;

/* send a command with binary bytes to the drive, and read its answer
   (up to max-1 characters) into reply: the status code, 99 if the drive
   can't be reached. The drive runs a command when its channel is
   unlistened (CLRCHN). */
static BANKED uint8_t dos_send(const uint8_t *cmd, uint8_t n, char *reply, uint8_t max)
{
    cbm_k_setnam("");
    cbm_k_setlfs(CMD_LFN, DRIVE, 15);
    if (cbm_k_open())
        return 99;
    cbm_k_chkout(CMD_LFN);
    for (uint8_t i = 0; i < n; ++i)
        cbm_k_ciout(cmd[i]);
    cbm_k_clrch();
    cbm_k_chkin(CMD_LFN);
    uint8_t k = 0;
    for (;;) {
        uint8_t c = cbm_k_chrin();
        if (c == 0x0D || (cbm_k_readst() & ~0x40))
            break;
        if (k + 1 < max)
            reply[k++] = (char)c;
        if (cbm_k_readst() & 0x40)
            break;
    }
    reply[k] = 0;
    cbm_k_clrch();
    cbm_k_close(CMD_LFN);
    if (k < 2)
        return 99;
    return (uint8_t)((reply[0] - '0') * 10 + (reply[1] - '0'));
}

static BANKED uint32_t hex8(const char *s)
{
    uint32_t v = 0;
    for (uint8_t i = 0; i < 8; ++i) {
        char c = s[i];
        v = (v << 4) | (uint8_t)(c <= '9' ? c - '0' : (c & 0x5F) - 'A' + 10);
    }
    return v;
}

/* file h's position and size (either may be NULL), as the drive says */
static BANKED bool ask_tell(int8_t h, uint32_t *pos, uint32_t *size)
{
    uint8_t cmd[2] = {'T', (uint8_t)(FIRST_LFN + h)};
    char r[32];   /* "07,pppppppp ssssssss,00,00" */
    if (dos_send(cmd, 2, r, sizeof r) != 7)
        return false;
    if (pos)
        *pos = hex8(r + 3);
    if (size)
        *size = hex8(r + 12);
    return true;
}

static BANKED bool ask_seek(int8_t h, uint32_t pos)
{
    uint8_t cmd[6] = {'P', (uint8_t)(FIRST_LFN + h), (uint8_t)pos,
                      (uint8_t)(pos >> 8), (uint8_t)(pos >> 16), (uint8_t)(pos >> 24)};
    char r[32];
    return dos_send(cmd, 6, r, sizeof r) < 20;
}

/* open file h again, after the drive closed it at its end: false if it
   can't be (then reading it finds nothing, as before) */
static BANKED bool reopen(int8_t h)
{
    uint8_t lfn = (uint8_t)(FIRST_LFN + h);
    cbm_k_close(lfn);
    char nm[HAL_NAME_MAX + 5];   /* briefly, on the C stack */
    uint8_t k = 0;
    for (; fname[h][k]; ++k)
        nm[k] = fname[h][k];
    if (fmode[h] == 'u') {   /* the others read (writing never ends) */
        nm[k++] = ',';
        nm[k++] = 'S';
        nm[k++] = ',';
        nm[k++] = 'M';
    }
    nm[k] = 0;
    cbm_k_setnam(nm);
    cbm_k_setlfs(lfn, DRIVE, lfn);
    if (cbm_k_open() || dos_status() >= 20) {
        cbm_k_close(lfn);
        return false;
    }
    at_eof[h] = false;
    after_cr[h] = false;
    return true;
}

/* At or past the end there's nothing to read: the ROM's DOS would give
   a stray byte there first (x16emu gives none), so reading is stopped
   here instead (at_eof). */
static BANKED bool seek_b(int8_t h, uint32_t pos)
{
    uint32_t size;
    if (in_use[h] != IN_DRIVE || (at_eof[h] && !reopen(h)) || !ask_seek(h, pos) ||
        !ask_tell(h, NULL, &size))
        return false;
    at_eof[h] = pos >= size;
    after_cr[h] = false;
    return true;
}

static BANKED bool tell_b(int8_t h, uint32_t *pos)
{
    if (in_use[h] != IN_DRIVE)
        return false;
    if (at_eof[h]) {   /* read to its end: the position is the size */
        uint32_t size;
        if (!reopen(h) || !ask_tell(h, NULL, &size) || !ask_seek(h, size))
            return false;
        at_eof[h] = true;   /* still nothing left to read */
        *pos = size;
        return true;
    }
    return ask_tell(h, pos, NULL);
}

/* hal_fopen opened handle h: remember how; an update file starts at
   its end (UCBLogo) */
static BANKED void opened_b(int8_t h, const char *name, char mode)
{
    uint8_t k = 0;
    for (; name[k] && k < HAL_NAME_MAX; ++k)
        fname[h][k] = name[k];
    fname[h][k] = 0;
    fmode[h] = mode;
    uint32_t size;
    if (mode == 'u' && in_use[h] == IN_DRIVE && ask_tell(h, NULL, &size))
        ask_seek(h, size);
}

/* ---- resident entry points (bank.h rule 2) --------------------------- */

__attribute__((noinline)) void file_opened(int8_t h, const char *name, char mode)
{
    FARV(BANK_SOUND, opened_b(h, name, mode));
}

__attribute__((noinline)) bool hal_ftell(int8_t h, uint32_t *pos)
{
    return FAR(BANK_SOUND, tell_b(h, pos));
}

__attribute__((noinline)) bool hal_fseek(int8_t h, uint32_t pos)
{
    return FAR(BANK_SOUND, seek_b(h, pos));
}
