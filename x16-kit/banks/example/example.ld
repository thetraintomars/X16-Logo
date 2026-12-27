/* example.ld — llvm-mos's cx16 linker script (a PRG loaded at $0801,
   with a BASIC SYS line), plus two code banks: sections .bank1.* and
   .bank2.* run at $A000 in RAM banks 1 and 2. Part of x16-kit (MIT
   licence; see ../README.md). For more banks, add a line to the
   OVERLAY and an ASSERT for each. */

__basic_zp_start = 0x0002;
__basic_zp_end = 0x0080;

MEMORY {
    ram (rw) : ORIGIN = 0x0801, LENGTH = 0x96ff
    /* the last 4 bytes of each bank hold pack_banks.py's signature */
    bankwin  : ORIGIN = 0xA000, LENGTH = 0x1ffc
}

INCLUDE commodore.ld

SECTIONS {
    /* every bank runs at $A000; the load addresses only need to be
       distinct, as the build cuts each section out separately */
    OVERLAY 0xA000 : AT (0x10000) {
        .bank1 { *(.bank1.text .bank1.text.* .bank1.rodata .bank1.rodata.* .bank1.data .bank1.data.*) }
        .bank2 { *(.bank2.text .bank2.text.* .bank2.rodata .bank2.rodata.* .bank2.data .bank2.data.*) }
    } >bankwin
}

ASSERT(SIZEOF(.bank1) <= 0x1ffc, "code bank 1 is full")
ASSERT(SIZEOF(.bank2) <= 0x1ffc, "code bank 2 is full")

/* the C soft stack starts below the KERNAL's variables and grows down */
__stack = 0x9f00;

OUTPUT_FORMAT {
    SHORT(ORIGIN(ram))
    TRIM(ram)
}
