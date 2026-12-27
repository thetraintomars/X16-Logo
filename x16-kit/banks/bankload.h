/* bankload.h — loading code banks from a file and checking them. Part
   of x16-kit (MIT licence; see README.md).

   pack_banks.py writes the banks into one headerless file, each padded
   to 8 KB and ending with a 4-byte signature: two letters of the
   program's choosing (its "id"), the bank's number, and $5A.

   The functions are in this header, to be compiled into the resident
   code of the file that includes it (once in a program): with the
   name, device and id given as constants, the compiler builds them
   into the code, which saves resident bytes. */
#ifndef X16KIT_BANKLOAD_H
#define X16KIT_BANKLOAD_H

#include <stdbool.h>
#include <stdint.h>

#include <cbm.h>

/* Loads banks first .. first + n - 1 from the file `name` on `device`
   (8 is the SD card) and checks each one's signature. False if the
   file is missing, short, or not the program's (another id, or banks
   in the wrong order): the program can't run its banked code then, so
   it should say so and stop. Call it from resident code, before any
   banked code runs. The bank register is left as it was. */
static inline bool bank_load(const char *name, uint8_t device, uint8_t first, uint8_t n,
                             const char id[2]);

/* The two halves of bank_load. bank_check alone suits banks put in
   place some other way (copied from a cartridge's ROM, say); a program
   that does both, depending, saves a copy of the check by calling
   bank_read when it must and bank_check once. */
static inline void bank_read(const char *name, uint8_t device, uint8_t first, uint8_t n);
static inline bool bank_check(uint8_t first, uint8_t n, const char id[2]);

#ifndef RAM_BANK   /* cx16.h has it too */
#define RAM_BANK (*(volatile uint8_t *)0x00)
#endif
#define BANKLOAD_SIG ((volatile uint8_t *)0xBFFC)

static inline bool bank_check(uint8_t first, uint8_t n, const char id[2])
{
    uint8_t saved = RAM_BANK;
    bool ok = true;
    for (uint8_t i = 0; i < n; ++i) {
        RAM_BANK = (uint8_t)(first + i);
        if (BANKLOAD_SIG[0] != id[0] || BANKLOAD_SIG[1] != id[1] || BANKLOAD_SIG[2] != first + i ||
            BANKLOAD_SIG[3] != 0x5A)
            ok = false;
    }
    RAM_BANK = saved;
    return ok;
}

static inline void bank_read(const char *name, uint8_t device, uint8_t first, uint8_t n)
{
    uint8_t saved = RAM_BANK;
    for (uint8_t i = 0; i < n; ++i) {   /* forget any earlier image */
        RAM_BANK = (uint8_t)(first + i);
        BANKLOAD_SIG[0] = 0;
    }
    /* a headerless load (secondary address 2) to $A000: the KERNAL
       moves on to the next bank each time it passes $BFFF */
    cbm_k_setnam(name);
    cbm_k_setlfs(1, device, 2);
    RAM_BANK = first;
    cbm_k_load(0, (void *)0xA000);
    RAM_BANK = saved;
}

static inline bool bank_load(const char *name, uint8_t device, uint8_t first, uint8_t n,
                             const char id[2])
{
    bank_read(name, device, first, n);
    return bank_check(first, n, id);
}

#endif
