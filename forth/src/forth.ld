/* forth.ld — the Forth prototype: llvm-mos's cx16 PRG layout plus
   nine banks run at $A000: 1-6 the interpreter, the compiler and the
   words written in C, 7 x16-kit/gfx and x16-kit/psg with the PSG sound
   words, 8 x16-kit/fm with the FM ones, 9 the kernel (the first code
   bank). Based on x16-kit/banks's
   example.ld. */

__basic_zp_start = 0x0002;
__basic_zp_end = 0x0080;

MEMORY {
    ram (rw) : ORIGIN = 0x0801, LENGTH = 0x96ff
    bankwin  : ORIGIN = 0xA000, LENGTH = 0x1ffc
}

INCLUDE commodore.ld

SECTIONS {
    OVERLAY 0xA000 : AT (0x10000) {
        .bank1 { *(.bank1.text .bank1.text.* .bank1.rodata .bank1.rodata.* .bank1.data .bank1.data.*) }
        .bank2 { *(.bank2.text .bank2.text.* .bank2.rodata .bank2.rodata.* .bank2.data .bank2.data.*) }
        .bank3 { *(.bank3.text .bank3.text.* .bank3.rodata .bank3.rodata.* .bank3.data .bank3.data.*) }
        .bank4 { *(.bank4.text .bank4.text.* .bank4.rodata .bank4.rodata.* .bank4.data .bank4.data.*) }
        .bank5 { *(.bank5.text .bank5.text.* .bank5.rodata .bank5.rodata.* .bank5.data .bank5.data.*) }
        .bank6 { *(.bank6.text .bank6.text.* .bank6.rodata .bank6.rodata.* .bank6.data .bank6.data.*) }
        .bank7 { *(.bank7.text .bank7.text.* .bank7.rodata .bank7.rodata.* .bank7.data .bank7.data.*) }
        .bank8 { *(.bank8.text .bank8.text.* .bank8.rodata .bank8.rodata.* .bank8.data .bank8.data.*) }
        .bank9 { *(.bank9.text .bank9.text.* .bank9.rodata .bank9.rodata.*) }
    } >bankwin
}

ASSERT(SIZEOF(.bank1) <= 0x1ffc, "bank 1 is full")
ASSERT(SIZEOF(.bank2) <= 0x1ffc, "bank 2 is full")
ASSERT(SIZEOF(.bank3) <= 0x1ffc, "bank 3 is full")
ASSERT(SIZEOF(.bank4) <= 0x1ffc, "bank 4 is full")
ASSERT(SIZEOF(.bank5) <= 0x1ffc, "bank 5 is full")
ASSERT(SIZEOF(.bank6) <= 0x1ffc, "bank 6 is full")
ASSERT(SIZEOF(.bank7) <= 0x1ffc, "bank 7 is full")
ASSERT(SIZEOF(.bank8) <= 0x1ffc, "bank 8 is full")
ASSERT(SIZEOF(.bank9) <= 0x1ffc, "bank 9 is full")

__stack = 0x9f00;

OUTPUT_FORMAT {
    SHORT(ORIGIN(ram))
    TRIM(ram)
}
