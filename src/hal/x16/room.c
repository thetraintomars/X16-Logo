/* room.c — the room left on the card (hal.h hal_room, hal_room_for),
   from a directory listing's last line. Code bank 19 (BANK_EVALSLOW): 18, with dir.c, was full. */
#include <cbm.h>

#include "core/bank.h"
#include "hal/hal.h"

#if defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#define BANKED
#else
#define BANKED __attribute__((section(".bank19.text"), noinline))
#pragma clang section rodata = ".bank19.rodata"
#endif

#include "dos.h"

#define DIR_LFN 11   /* as dir.c: the two never run at once */

static BANKED uint8_t dir_byte(bool *end)
{
    uint8_t c = cbm_k_chrin();
    if (cbm_k_readst())
        *end = true;
    return c;
}

/* The listing's last line has the free space in its size field: "KB
   FREE." on an SD card (ROM r49; a bigger card may say MB or GB), or
   "BLOCKS FREE." for x16emu's host folder, which writing can't damage:
   no limit then, nor if the drive can't be asked. A pattern matching
   nothing keeps the listing short (a file that matches is skipped). */
uint32_t hal_room_kb = HAL_ROOM_ANY_KB;   /* resident (hal.h) */

static BANKED void room_read_b(void)
{
    hal_room = HAL_ROOM_ANY;
    hal_room_kb = HAL_ROOM_ANY_KB;
    cbm_k_setnam("$:ZQXJ*");
    cbm_k_setlfs(DIR_LFN, DRIVE, 0);
    if (cbm_k_open() || dos_status() >= 20) {
        cbm_k_close(DIR_LFN);
        return;
    }
    bool end = false;
    uint8_t shift = 0xFF;   /* KB 0, MB 10, GB 20: to KB */
    uint16_t free = 0;
    cbm_k_chkin(DIR_LFN);
    dir_byte(&end);   /* the load address */
    dir_byte(&end);
    while (!end) {
        uint8_t lo = dir_byte(&end), hi = dir_byte(&end);
        if (end || (lo == 0 && hi == 0))
            break;
        uint16_t n = dir_byte(&end);
        n |= (uint16_t)(dir_byte(&end) << 8);
        uint8_t c, q = 0, k = 0;
        char u[2] = {0, 0};
        while (!end && (c = dir_byte(&end)) != 0) {
            if (c == '"')
                ++q;
            else if (!q && c != ' ' && k < 2)
                u[k++] = (char)c;
        }
        if (q)   /* the disk's name ("X16"), or an entry */
            continue;
        free = n;
        if (u[1] == 'B')
            shift = u[0] == 'K' ? 0 : u[0] == 'M' ? 10 : u[0] == 'G' ? 20 : 0xFF;
    }
    cbm_k_clrch();
    cbm_k_close(DIR_LFN);
    (void)dos_status();   /* as dir_close_b */
    if (shift == 0xFF)
        return;
    /* in KB, then pages (4 to a KB); 16 MB or more: HAL_ROOM_MAX */
    uint32_t kb = (uint32_t)free << shift;
    kb = kb > HAL_MARGIN_KB ? kb - HAL_MARGIN_KB : 0;
    hal_room_kb = kb;
    hal_room = kb >= HAL_ROOM_MAX / 4 ? HAL_ROOM_MAX : (uint16_t)(kb * 4);
}

static BANKED bool room_for_b(uint32_t n)
{
    room_read_b();
    return hal_room == HAL_ROOM_ANY || (n + 255) >> 8 <= hal_room;
}

/* ---- resident entry points (bank.h rule 2) --------------------------- */

__attribute__((noinline)) bool hal_room_for(uint32_t n) { return FAR(BANK_EVALSLOW, room_for_b(n)); }
