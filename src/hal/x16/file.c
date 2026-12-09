/* file.c — reading text files through the KERNAL (one at a time), for
   the Logo library (LOGOLIB/NAME.LG next to LOGO.PRG). Uses logical
   file 4; the test build's TEST.LG input uses 2 and 3, and both select
   their channel per line (CHKIN ... CLRCHN), so they don't interfere. */
#include <cbm.h>

#include "hal/hal.h"

#define FILE_LFN 4
#define CMD_LFN 15

static bool file_eof;

/* the drive's status code (00 = OK, 62 = file not found, ...) */
static uint8_t dos_status(void)
{
    cbm_k_setnam("");
    cbm_k_setlfs(CMD_LFN, 8, 15);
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

bool hal_file_open(const char *name)
{
    cbm_k_setnam(name);
    cbm_k_setlfs(FILE_LFN, 8, 4);
    if (cbm_k_open())
        return false;
    if (dos_status() >= 20) {   /* 00-19 are OK messages */
        cbm_k_close(FILE_LFN);
        return false;
    }
    file_eof = false;
    return true;
}

int hal_file_readline(char *buf, uint16_t max)
{
    if (file_eof)
        return -1;
    uint16_t n = 0;
    bool got_line = false;
    cbm_k_chkin(FILE_LFN);
    for (;;) {
        uint8_t c = cbm_k_chrin();
        uint8_t st = cbm_k_readst();
        if (st & ~0x40) {             /* error: no byte */
            file_eof = true;
            break;
        }
        if (c == '\n' || c == '\r')
            got_line = true;
        else if (n + 1 < max)
            buf[n++] = (char)c;
        if (st & 0x40) {              /* that was the last byte */
            file_eof = true;
            break;
        }
        if (got_line)
            break;
    }
    cbm_k_clrch();
    buf[n] = 0;
    if (file_eof && n == 0 && !got_line)
        return -1;
    return n;
}

void hal_file_close(void) { cbm_k_close(FILE_LFN); }
