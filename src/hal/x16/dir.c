/* dir.c — directory listings (DIR, FILES, DIRS) through CMDR-DOS (SD
   card, or the host filesystem in x16emu): x16-kit/dos's, in this bank
   (src/dos_config.h); split from file.c, as the two don't fit one code
   bank. Code bank 18 (BANK_DIR; it has moved as
   banks filled: see core/bank.h), behind resident wrappers at the end.
   Strings passed in must be in low RAM. The cartridge's library isn't
   listed (file.c), and the room left on the card is read by room.c.
   Closing files (hal_fclose) is here too, as bank 15 (file.c) and 19
   (room.c) were full: it checks how writing went. */
#include <cbm.h>

#include "core/bank.h"
#include "hal/hal.h"

#if defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#define BANKED
#else
#define BANKED __attribute__((section(".bank18.text"), noinline))
#pragma clang section rodata = ".bank18.rodata"
#endif

#include "drive.h"  /* DRIVE */
#include "dos.h"    /* x16-kit/dos */
#include "file.h"

#define DIR_LFN 11   /* (x16-kit/dos's DOS_DIR_LFN: dos_config.h) */

/* ---- directory listings: x16-kit/dos (dos_dir_open, dos_dir_next,
   dos_dir_close, in this bank: src/dos_config.h) -------------------- */

/* a DOS command on the command channel ("S:..."); true if it worked */
static BANKED bool dos_command_ok(const char *cmd) { return dos_command(cmd) < 20; }

/* a file written to is checked as it closes: CMDR-DOS reports some
   failures only then (a full card: "20,READ ERROR") */
static BANKED uint8_t fclose_b(int8_t h)
{
    if (h < 0 || h >= HAL_FILES || !in_use[h])
        return 0;
    uint8_t r = wrote[h];
    wrote[h] = 0;
    if (in_use[h] == IN_DRIVE) {
        cbm_k_close((uint8_t)(FIRST_LFN + h));
        if ((r & WROTE) && dos_status(0, 0) >= 20)
            r |= HAL_WERR;
    }
    in_use[h] = 0;
    return r & (HAL_CUT | HAL_WERR);
}

/* ---- resident entry points (bank.h rule 2) --------------------------- */

FAR_STUB(bool, hal_dir_open, (const char *path, const char *pattern, bool dirs_only), (path, pattern, dirs_only), BANK_DIR, dos_dir_open)

/* a C wrapper, not a FAR_STUB: link-time optimisation passes its
   constant inputs on into the target, which a stub would stop */
__attribute__((noinline)) bool hal_dir_next(char *name, uint8_t max, bool *is_dir)
{
    return FAR(BANK_DIR, dos_dir_next(name, max, is_dir));
}

FARV_STUB(hal_dir_close, (void), (), BANK_DIR, dos_dir_close)

FAR_STUB(uint8_t, hal_fclose, (int8_t h), (h), BANK_DIR, fclose_b)

/* ERASEFILE: the DOS scratch command, "S:name"; false if there was no
   such file. Its answer can't say (ROM r49 on an SD card: "01, FILES
   SCRATCHED,00,00", a count of 0; x16emu's host folder: a count of 0
   even when it erased one), so the file is opened to read first, as
   FILEP does (DIR_LFN: no listing is open meanwhile). */
static BANKED bool fdelete_b(const char *name)
{
    cbm_k_setnam(name);
    cbm_k_setlfs(DIR_LFN, DRIVE, DIR_LFN);
    bool there = !cbm_k_open() && dos_status(0, 0) < 20;
    cbm_k_close(DIR_LFN);
    if (!there)
        return false;
    char cmd[HAL_NAME_MAX + 3];   /* on the C stack: low RAM */
    char *p = cmd;
    *p++ = 'S';
    *p++ = ':';
    while (*name && p < cmd + sizeof cmd - 1)
        *p++ = *name++;
    *p = 0;
    dos_command_ok(cmd);
    return true;
}

FAR_STUB(bool, hal_fdelete, (const char *name), (name), BANK_DIR, fdelete_b)
